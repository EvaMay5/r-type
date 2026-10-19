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

---

## Create an entity

```cpp
rengine::Registry &r = engine.getRegistry();
auto &res = engine.getRessourceManager();

rengine::entity_t enemy = r.spawnEntity();
r.addComponent(enemy, rengine::Sprite(res.getTexture("assets/enemy.gif")));
r.addComponent(enemy, rengine::Transform(800, 100));
r.addComponent(enemy, rengine::Velocity(-2, 0));
r.addComponent(enemy, rengine::HitBox(36, 36));
r.addComponent(enemy, rengine::Life(3));
```

With a `Transform` and a `Sprite` it is drawn. With a `Velocity` it moves. With a
`HitBox` it collides. You choose the behaviour by choosing the components.

## Add a new component

1. Create a struct. Put it in `R-engine/src/components/` if every game could use it,
   or in `R-type/server/src/components/` / `R-type/client/src/components/` if it is specific to R-Type.

   ```cpp
   namespace rtype {
       struct Score {
           int value = 0;
       };
   }
   ```

2. Register it **once**, before using it:
   - engine component → in `Engine::registerDefaultComponents()` (`R-engine/src/Engine.cpp`)
   - game component → in `Main.cpp`: `r.registerComponent<rtype::Score>();`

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
   - engine system → in `Engine::registerDefaultSystems()`
   - game system → in `Main.cpp`: `engine.registerSystem(std::make_unique<rtype::ScoreSystem>());`

Systems run in registration order (see [Architecture](architecture.md#system-order)).

## Load assets (and the path rule)

```cpp
auto &res = engine.getRessourceManager();
sf::Texture &tex = res.getTexture("assets/player.gif");
sf::SoundBuffer &buf = res.getSoundBuffer("assets/shoot.wav");
sf::Font &font = res.getFont("assets/font.ttf");
```

Each file is loaded only once; the next calls return the cached one.

> **Path rule (important).** The `ResourceManager` puts `assetsRoot` (`"assets"`) in
> front of the path, but only **after** `engine.run()` has started.
> - Code in `main()` before `run()` → write `"assets/player.gif"`.
> - Code that runs during the game (systems, event callbacks) → write `"player.gif"`.
>
> In both cases, start the game from the root of the repository.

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
auto &bgTexture = res.getTexture("assets/background.png");
bgTexture.setRepeated(true);                        // required: the image loops
float bgScale = 450.f / bgTexture.getSize().y;      // fill the window height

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
engine.getSoundManager().playMusic("assets/music.wav");        // volume 50 by default
engine.getSoundManager().playMusic("assets/music.wav", 100.f);

// sound effect, each time it happens
auto &shoot = engine.getRessourceManager().getSoundBuffer("shoot.wav");
engine.getSoundManager().play({.buffer = shoot});
engine.getSoundManager().play({.buffer = shoot, .volume = 60.f, .pitch = 1.2f});
```

Calling `playMusic` again replaces the current music. `stopAll()` stops everything.
Prefer `.ogg` over `.wav` for music: same quality for the player, files about 10× smaller.

## React to a key

Two ways:

- **Held keys** (movement): ask the `InputManager` every frame, in a system.

  ```cpp
  if (e.getInputManager().isKeyDown(rengine::InputManager::Key::Left)) { ... }
  ```

- **One-time actions** (shoot, pause): subscribe to `OnKeyPressed` or `OnKeyReleased`.

  ```cpp
  engine.getEventBus().subscribe<rengine::OnKeyReleased>([&](const rengine::OnKeyReleased &e) {
      if (e.event.code == sf::Keyboard::Key::Space) {
          // spawn a missile
      }
  });
  ```
