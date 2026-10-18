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
- [Send a message or replicate a component over the network](network.md#how-to-add-a-networked-message)

---

## Create an entity

```cpp
rengine::Registry &r = engine.getRegistry();
auto &res = engine.getResourceManager();

rengine::entity_t enemy = r.spawnEntity();
r.addComponent(enemy, rengine::Sprite(res.getTexture("enemy.gif")));
r.addComponent(enemy, rengine::Transform(800, 100));
r.addComponent(enemy, rengine::Velocity(-2, 0));
r.addComponent(enemy, rengine::HitBox(36, 36));
r.addComponent(enemy, rengine::Life(3));
```

With a `Transform` and a `Sprite` it is drawn. With a `Velocity` it moves. With a
`HitBox` it collides. You choose the behaviour by choosing the components.

In a networked game, gameplay entities are created **on the server** with a
`Replicated{archetype}` component and no `Sprite`: the clients add the sprite in the
archetype setup (see [Networking](network.md#client)).

To destroy an entity, call `r.markForDestroy(entity)`; it is removed at the end of the tick.

## Add a new component

1. Create a struct. Put it in `R-engine/src/components/` if every game could use it,
   or in `R-type/src/components/` if it is specific to R-Type.

   ```cpp
   namespace rtype {
       struct Score {
           int value = 0;
       };
   }
   ```

2. Register it **once**, before using it:
   - engine component → in `Engine::registerDefaultComponents()` (`R-engine/src/Engine.cpp`)
   - game component → where the game sets up its engine: `r.registerComponent<rtype::Score>();`
     (in `registerShared` if both the client and the server use it)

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
   - game system → `engine.registerSystem(std::make_unique<rtype::ScoreSystem>());`
     Gameplay goes in the tick stage (the default). Display-only logic goes in
     `rengine::SystemStage::Frame`, which a headless server never runs.

Systems run in registration order (see [Architecture](architecture.md#system-order)).

## Load assets (and the path rule)

```cpp
auto &res = engine.getResourceManager();
sf::Texture &tex = res.getTexture("player.gif");
sf::SoundBuffer &buf = res.getSoundBuffer("shoot.wav");
sf::Font &font = res.getFont("font.ttf");
```

Each file is loaded only once; the next calls return the cached one.

> **Path rule.** Paths are relative to `EngineConfig::assetsRoot` (`"assets"`), always:
> write `"player.gif"`, not `"assets/player.gif"`. Start the game from the root of the
> repository, or set `assetsRoot` to an absolute path.

If a texture is missing, you get a magenta square instead, and if a sound is missing,
silence (both with an error in the terminal). A missing font makes `getFont` throw a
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
engine.getSoundManager().playMusic("music.wav");        // volume 50 by default
engine.getSoundManager().playMusic("music.wav", 100.f);

// sound effect, each time it happens
auto &shoot = engine.getResourceManager().getSoundBuffer("shoot.wav");
engine.getSoundManager().play({.buffer = shoot});
engine.getSoundManager().play({.buffer = shoot, .volume = 60.f, .pitch = 1.2f});
```

Calling `playMusic` again replaces the current music. `stopAll()` stops everything.
Prefer `.ogg` over `.wav` for music: same quality for the player, files about 10× smaller.

## React to a key

Gameplay never reads the keyboard directly: it reads **actions**, so the same code works
for a local player and for a remote one (whose actions come from the network).

1. Give the action a bit, in code shared by client and server. Bits 0-3 are the
   engine's Up/Down/Left/Right (bound to the arrow keys by default):

   ```cpp
   namespace actions { inline constexpr std::uint32_t Fire = rengine::actions::Custom << 0; }
   ```

2. Bind keys to it on the client:

   ```cpp
   engine.getInputManager().bind(sf::Keyboard::Key::Space, actions::Fire);
   ```

3. Read it in a system, from the entity's `ActionState`:

   ```cpp
   if (actionState->isDown(actions::Fire)) { ... }       // held
   if (actionState->justPressed(actions::Fire)) { ... }  // this tick only
   ```

For something that only matters locally (open a menu, toggle the music), subscribe to
`OnKeyPressed` / `OnKeyReleased` instead:

```cpp
engine.getEventBus().subscribe<rengine::OnKeyReleased>([&](const rengine::OnKeyReleased &e) {
    if (e.event.code == sf::Keyboard::Key::M) { /* ... */ }
});
```
