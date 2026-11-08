# How-to guides

Short, practical recipes for the most common tasks.

- [Create an entity](#create-an-entity)
- [Add a new component](#add-a-new-component)
- [Add a new system](#add-a-new-system)
- [Load assets (and the path rule)](#load-assets-and-the-path-rule)
- [Add an animation](#add-an-animation)
- [Add a scrolling background](#add-a-scrolling-background)
- [Play music and sound effects](#play-music-and-sound-effects)
- [React to a key](#react-to-a-key)
- [Write an engine module](#write-an-engine-module)
- [Add a networked entity type](#add-a-networked-entity-type)

---

## Create an entity

```cpp
rengine::Registry &r = engine.getRegistry();
auto &res = engine.getModule<rengine::ResourceManager>();   // client only

rengine::entity_t enemy = r.spawnEntity();
r.addComponent(enemy, rengine::Sprite(res.loadTexture("enemy.gif")));
r.addComponent(enemy, rengine::Transform(800, 100));
r.addComponent(enemy, rengine::Velocity(-2, 0));
r.addComponent(enemy, rengine::HitBox(36, 36));
r.addComponent(enemy, rengine::Life(3));
```

With a `Transform` and a `Sprite` it is drawn. With a `Velocity` it moves. With a
`HitBox` it collides. You choose the behaviour by choosing the components.

In R-Type, gameplay entities are only created by the **server**, in each room's world (`R-type/server/src/World.cpp`),
without any `Sprite`. The client creates the visual entity when it first sees it in a
snapshot (`GameClient::spawn()` in `R-type/client/src/GameClient.cpp`).

## Add a new component

1. Create a struct. Put it in `R-engine/core/src/components/` if every game could use it
   and it needs no library, in `R-engine/modules/<module>/src/components/` if it belongs
   to a module (e.g. graphics), or in `R-type/{server,client}/src/components/` if it is
   specific to R-Type.

   ```cpp
   namespace rtype {
       struct Score {
           int value = 0;
       };
   }
   ```

2. Register it **once**, before using it:
   - core component → `Engine::registerDefaultComponents()` (`R-engine/core/src/Engine.cpp`)
   - module component → in the module's constructor
   - game component → in `World`'s constructor on the server, in the client's
     `Main.cpp` on the client: `r.registerComponent<rtype::Score>();`

Using a component that was never registered throws an exception (`std::out_of_range`
from `getComponents`).

## Add a new system

1. Create a class that inherits from `rengine::ISystem` and overrides `operator()`:

   ```cpp
   namespace rtype {
       class ScoreSystem : public rengine::ISystem {
       public:
           void operator()(rengine::Engine &e) override
           {
               auto &scores = e.getRegistry().getComponents<Score>();
               for (std::size_t i = 0; i < scores.size(); ++i) {
                   if (!scores[i])
                       continue;
                   // ... logic for entity i ...
               }
           }
       };
   }
   ```

2. Register it:
   - core system → `Engine::registerDefaultSystems()`
   - game system → `engine.registerSystem(std::make_unique<rtype::ScoreSystem>());`
   - before / after the physics → `rengine::SystemStage::PreUpdate` / `PostUpdate`
   - drawing-related system → `engine.registerSystem(..., rengine::SystemStage::Render)`
     (runs once per frame, before display, instead of once per tick)

   A system that needs a module gets it with `e.getModule<rengine::GraphicsManager>()`.

Systems run stage by stage, then in registration order inside a stage (see
[Architecture](architecture.md#systems)).

## Load assets (and the path rule)

```cpp
auto &res = engine.getModule<rengine::ResourceManager>();
rengine::TextureId tex = res.loadTexture("player.gif");
rengine::SoundId shoot = res.loadSound("shoot.wav");
rengine::FontId font = res.loadFont("font.ttf");

sf::Texture &texture = res.getTexture(tex);   // only when you need the SFML object
```

Each file is loaded only once; the next calls return the same id.

Components never hold an asset, only its id (`Sprite::texture`, `AnimationClip::texture`,
`SoundCommand::sound`). The `ResourceManager` owns every asset and resolves the id when
the asset is drawn or played, so components stay small and copyable and never dangle.
Load once (at startup or in a constructor), keep the id, and pass it around.

> **Path rule.** Paths are relative to the root given to the module
> (`addModule<rengine::ResourceManager>("assets")`), before and after `run()`. Start the client from the root of the repository
> so `assets/` is found.

If a texture is missing, `loadTexture` returns `ResourceManager::DEFAULT_TEXTURE`, a
magenta square (and SFML prints an error in the terminal). A missing sound gives
`ResourceManager::DEFAULT_SOUND`, which is silent. A missing font makes `loadFont` throw a
`std::runtime_error`. An unknown id passed to `getTexture` / `getSound` resolves to the
default; `getFont` throws `std::out_of_range`.

## Add an animation

An `AnimationSet` is a map of named clips. A clip is a list of rectangles in the
spritesheet.

```cpp
auto anims = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
    // 8 frames of 33x36, in one row starting at (0, 0), 100 ms each, looping
    {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    // cells (3,1) then (4,1) of a 33x17 grid, 300 ms each, played once
    {"tiltUp", rengine::AnimationClip(33, 17, {{3, 1}, {4, 1}}, 300, false)},
});

r.addComponent(entity, rengine::Animation(anims, "fly"));
```

To change the clip from a system: `rengine::AnimationSystem::play(*animation, "tiltUp");`.
Share the same `AnimationSet` between all entities of the same kind (it is a
`shared_ptr`).

## Add a scrolling background

```cpp
rengine::TextureId bgTexture = res.loadTexture("background.png");
res.getTexture(bgTexture).setRepeated(true);                    // required: the image loops
float bgScale = 1080.f / res.getTexture(bgTexture).getSize().y; // fill the world height

rengine::entity_t bg = r.spawnEntity();
r.addComponent(bg, rengine::Sprite(bgTexture, -10)); // negative zIndex: behind everything
r.addComponent(bg, rengine::Transform(0, 0, 0, bgScale));
r.addComponent(bg, rengine::ScrollingBackground(50)); // 1 pixel every 50 ms
```

How it works: the sprite never moves. `BackgroundScrollSystem` slides the
`textureRect` (the part of the image that is shown) to the right, so the image looks
like it moves left. Because the texture is repeated, the part past the right edge shows
the start of the image again. Smaller `frameDuration` = faster scrolling.

## Play music and sound effects

There are two kinds of sound:

| | Music | Sound effect |
|---|---|---|
| For | background music, long files | shots, explosions, short files |
| Function | `playMusic(path, volume)` | `play(SoundCommand)` |
| Loaded | streamed from disk while playing | fully in memory (cached) |
| Loops | yes | no (unless `.loop = true`) |
| At the same time | only one | as many as you want |

```cpp
// music, once at the start
auto &sound = engine.getModule<rengine::SoundManager>();
sound.playMusic("music.wav");        // volume 50 by default
sound.playMusic("music.wav", 100.f);

// sound effect, each time it happens
rengine::SoundId shoot = engine.getModule<rengine::ResourceManager>().loadSound("shoot.wav");
sound.play({.sound = shoot});
sound.play({.sound = shoot, .volume = 60.f, .pitch = 1.2f});
```

Calling `playMusic` again replaces the current music. `stopMusic()` stops it, `stopAll()`
stops everything.
Prefer `.ogg` over `.wav` for music: same quality for the player, files about 10× smaller.

## React to a key

Two ways:

- **Held keys** (movement): ask the `InputManager` every tick.

  ```cpp
  if (engine.getModule<rengine::InputManager>().isKeyDown(rengine::InputManager::Key::Left)) { ... }
  ```

  In R-Type the client never moves anything itself: `Client::sendInput()` turns the
  held keys into a `buttons` byte and sends it in PLAYER_INPUT; the server moves the ship.

- **One-time actions** (shoot, pause): subscribe to `OnKeyPressed` or `OnKeyReleased`.

  ```cpp
  engine.getEventBus().subscribe<rengine::OnKeyReleased>([&](const rengine::OnKeyReleased &e) {
      if (e.event.code == sf::Keyboard::Key::Space) {
          // spawn a missile
      }
  });
  ```

## Write an engine module

A module adds an optional capability to the engine. Example: an FPS counter.

```cpp
// R-engine/modules/stats/src/StatsModule.hpp
namespace rengine {
    class StatsModule : public IModule {
    public:
        StatsModule(Engine &engine, bool print = true) : _engine(engine), _print(print) {
            // register components / systems here, check dependencies with getModule<T>()
        }
        void endFrame() override { ++_frames; }
        void shutdown() override { if (_print) std::cout << _frames << " frames\n"; }
    private:
        Engine &_engine;
        bool _print;
        std::size_t _frames = 0;
    };
}
```

1. Put it in `R-engine/modules/<name>/src/` (with `components/`, `systems/`, `events/`
   subfolders if needed).
2. Declare it in `R-engine/CMakeLists.txt`:
   `rengine_add_module(stats SOURCES StatsModule.cpp DEPENDS ...)`.
3. Link `r-engine-stats` and add it: `engine.addModule<rengine::StatsModule>(true);`

Only override the hooks you need (see [Architecture](architecture.md#engine-and-modules)).

## Add a networked entity type

Example: a new enemy that both sides must know.

1. **Protocol.** Add the id to `rtype::net::EntityType` (`R-type/common/src/Protocol.hpp`)
   and to the table in [Protocol specification](protocol.md).
2. **Server.** Add a `World::spawnXxx()` that calls `spawnReplicated(type)` and adds
   the gameplay components (`Transform`, `Velocity`, `HitBox`, `Life`, `Team`...). Destroy
   it with `World::destroy()` (or a `DeathEvent`).
3. **Client.** Add a `case` in `GameClient::spawn()` with its `Sprite` / `Animation`.

Nothing else: the snapshot already carries every entity with a `NetworkIdentity`, and an
entity missing from a snapshot disappears on the client.
