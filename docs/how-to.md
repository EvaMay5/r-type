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
r.addComponent(enemy, rengine::Sprite(res.getTexture("enemy.gif")));
r.addComponent(enemy, rengine::Transform(800, 100));
r.addComponent(enemy, rengine::Velocity(-2, 0));
r.addComponent(enemy, rengine::HitBox(36, 36));
r.addComponent(enemy, rengine::Life(3));
```

With a `Transform` and a `Sprite` it is drawn. With a `Velocity` it moves. With a
`HitBox` it collides. You choose the behaviour by choosing the components.

In R-Type, gameplay entities are only created by the **server** (`R-type/server/src/game/Game.cpp`),
without any `Sprite`. The client creates the visual entity when it first sees it in a
snapshot (`R-type/client/src/world/EntityFactory.cpp`).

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
   - game component → in the game's constructor (`Game` on the server, `Client` on the
     client): `r.registerComponent<rtype::Score>();`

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

Systems run in registration order (see [Architecture](architecture.md#system-order)).

## Load assets (and the path rule)

```cpp
auto &res = engine.getModule<rengine::ResourceManager>();
sf::Texture &tex = res.getTexture("player.gif");
sf::SoundBuffer &buf = res.getSoundBuffer("shoot.wav");
sf::Font &font = res.getFont("font.ttf");
```

Each file is loaded only once; the next calls return the cached one.

> **Path rule.** Paths are relative to the root given to the module
> (`addModule<rengine::ResourceManager>("assets")`), before and after `run()`. Start the client from the root of the repository
> so `assets/` is found.

If a texture is missing, you get a magenta square instead (and an SFML error in the
terminal). If a sound or a font is missing, `getSoundBuffer` / `getFont` throw a
`std::runtime_error`.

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
auto &bgTexture = res.getTexture("background.png");
bgTexture.setRepeated(true);                        // required: the image loops
float bgScale = 1080.f / bgTexture.getSize().y;     // fill the world height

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
auto &shoot = engine.getModule<rengine::ResourceManager>().getSoundBuffer("shoot.wav");
sound.play({.buffer = shoot});
sound.play({.buffer = shoot, .volume = 60.f, .pitch = 1.2f});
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

1. **Protocol.** If it needs a new `type` value, add it to `rtnp::EntityType`
   (`R-protocol/src/Protocol.hpp`) and to the table in section 7.3 of the RTNP document.
   Clients that don't know a type ignore it, so old clients keep working.
2. **Server.** Spawn it in `Game` with `spawnReplicated(type)` and give it its gameplay
   components (`Transform`, `Velocity`, `HitBox`, `Life`, `Team`...). Anything with a
   `NetworkIdentity` component is sent in every snapshot by `SnapshotSystem`.
3. **Client.** Add a `case` in `EntityFactory::create` that gives it a `Sprite` (and an
   `Animation`). Sizes shared by both sides go in `R-type/common/GameConstants.hpp`.

Destroying it on the server (a `DeathEvent`) sends ENTITY_DESTROY automatically.
