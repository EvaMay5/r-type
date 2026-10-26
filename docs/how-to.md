# RFC: Developer Procedures

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-5                                  October 2026
Category: Informational

                  R-Engine and R-Type Developer Procedures
```

## Status of This Memo

This memo gives step-by-step procedures for the most common development
tasks on R-Engine and R-Type. Distribution of this memo is unlimited.

## Abstract

Each section of this memo is one procedure: what to do, in which file, and
what to check afterwards. The procedures assume the concepts of
[RTD-1](architecture.md) (modules, stages) and [RTD-2](ecs.md) (entities,
components, systems).

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions](#2-conventions)
3. [Create an Entity](#3-create-an-entity)
4. [Add a New Component](#4-add-a-new-component)
5. [Add a New System](#5-add-a-new-system)
6. [Load Assets](#6-load-assets)
7. [Add an Animation](#7-add-an-animation)
8. [Add a Scrolling Background](#8-add-a-scrolling-background)
9. [React to a Key](#9-react-to-a-key)
10. [Play Music and Sound Effects](#10-play-music-and-sound-effects)
11. [Write an Engine Module](#11-write-an-engine-module)
12. [Add a Networked Entity Type](#12-add-a-networked-entity-type)
13. [Security Considerations](#13-security-considerations)
14. [References](#14-references)

## 1. Introduction

The procedures are short on purpose: they show the minimal working code and
point to the memo that explains why.

## 2. Conventions

The key words "MUST", "MUST NOT", "SHOULD", "SHOULD NOT" and "MAY" are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

## 3. Create an Entity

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

With a `Transform` and a `Sprite` it is drawn. With a `Velocity` it moves.
With a `HitBox` it collides. The behavior is chosen by choosing the
components.

In R-Type, gameplay entities MUST be created only by the **server**
(`R-type/server/src/GameServer.cpp`), without any `Sprite`. The client creates
the visual entity when it first sees it in a snapshot (`GameClient::spawn()`
in `R-type/client/src/GameClient.cpp`).

## 4. Add a New Component

1. Create a struct with data only:

   ```cpp
   namespace rtype {
       struct Score {
           int value = 0;
       };
   }
   ```

2. Put it in the right place:

   | If the component... | Put it in |
   |---|---|
   | could be used by any game and needs no library | `R-engine/core/src/components/` |
   | belongs to a module (e.g. graphics) | `R-engine/modules/<module>/src/components/` |
   | is specific to R-Type | `R-type/{server,client}/src/components/` |

3. Register it **once**, before using it:

   | Kind | Where |
   |---|---|
   | Core component | `Engine::registerDefaultComponents()` (`R-engine/core/src/Engine.cpp`) |
   | Module component | the module's constructor |
   | Game component | `GameServer`'s constructor on the server, the client's `Main.cpp` on the client: `r.registerComponent<rtype::Score>();` |

4. Add it to the tables of [RTD-2](ecs.md).

Using a component that was never registered throws `std::out_of_range` from
`getComponents`.

## 5. Add a New System

1. Create a class that derives from `rengine::ISystem` and overrides
   `operator()`:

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

   | Kind | How |
   |---|---|
   | Core system | `Engine::registerDefaultSystems()` |
   | Game system | `engine.registerSystem(std::make_unique<rtype::ScoreSystem>());` |
   | Before / after the physics | add `rengine::SystemStage::PreUpdate` / `PostUpdate` |
   | Drawing-related | add `rengine::SystemStage::Render` (runs once per frame, before display, instead of once per tick) |

3. A system that needs a module gets it with
   `e.getModule<rengine::GraphicsManager>()`.
4. Add it to the tables of [RTD-2](ecs.md).

Systems run in registration order inside a stage (see
[RTD-1, Section 5.3](architecture.md#53-system-order)).

## 6. Load Assets

```cpp
auto &res = engine.getModule<rengine::ResourceManager>();
sf::Texture &tex = res.getTexture("player.gif");
sf::SoundBuffer &buf = res.getSoundBuffer("shoot.wav");
sf::Font &font = res.getFont("font.ttf");
```

Each file is loaded only once; the next calls return the cached one.

Paths are relative to the root given to the module
(`addModule<rengine::ResourceManager>("assets")`), before and after `run()`.
The client MUST be started from the root of the repository so `assets/` is
found.

| Missing file | Result |
|---|---|
| Texture | A magenta square, and an SFML error in the terminal. |
| Sound or font | `getSoundBuffer` / `getFont` throw `std::runtime_error`. |

## 7. Add an Animation

An `AnimationSet` is a map of named clips. A clip is a list of rectangles in
the spritesheet.

```cpp
auto anims = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
    // 8 frames of 33x36, in one row starting at (0, 0), 100 ms each, looping
    {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    // cells (3,1) then (4,1) of a 33x17 grid, 300 ms each, played once
    {"tiltUp", rengine::AnimationClip(33, 17, {{3, 1}, {4, 1}}, 300, false)},
});

r.addComponent(entity, rengine::Animation(anims, "fly"));
```

1. To change the clip from a system:
   `rengine::AnimationSystem::play(*animation, "tiltUp");`.
2. All entities of the same kind SHOULD share the same `AnimationSet` (it is a
   `shared_ptr`).

## 8. Add a Scrolling Background

```cpp
auto &bgTexture = res.getTexture("background.png");
bgTexture.setRepeated(true);                                            // required: the image loops
float bgScale = engine.getConfig().worldSize.y / bgTexture.getSize().y; // fill the world height

rengine::entity_t bg = r.spawnEntity();
r.addComponent(bg, rengine::Sprite(bgTexture, -10));    // negative zIndex: behind everything
r.addComponent(bg, rengine::Transform(0, 0, 0, bgScale));
r.addComponent(bg, rengine::ScrollingBackground(50));   // 1 pixel every 50 ms
```

The sprite never moves. `BackgroundScrollSystem` slides the `textureRect`
(the part of the image that is shown) to the right, so the image looks like it
moves left. Because the texture is repeated, the part past the right edge
shows the start of the image again. A smaller `frameDuration` scrolls faster.

## 9. React to a Key

| Need | Method |
|---|---|
| Held keys (movement) | Ask the `InputManager` every tick. |
| One-time actions (ready, pause) | Subscribe to `OnKeyPressed` or `OnKeyReleased`. |

```cpp
// held key, in a system
if (engine.getModule<rengine::InputManager>().isKeyDown(rengine::InputManager::Key::Left)) { ... }

// one-time action
engine.getEventBus().subscribe<rengine::OnKeyPressed>([&](const rengine::OnKeyPressed &e) {
    if (e.event.code == sf::Keyboard::Key::Enter) {
        // toggle ready
    }
});
```

In R-Type, the client MUST NOT move gameplay entities by itself:
`InputSendSystem` turns the held keys into the `Keys` byte of an `Input`
packet ([RTNP-3, Section 6.4](protocol.md#64-input-3-c-s)), and the server
moves the ship.

## 10. Play Music and Sound Effects

| | Music | Sound effect |
|---|---|---|
| For | background music, long files | shots, explosions, short files |
| Function | `playMusic(path, volume)` | `play(SoundCommand)` |
| Loaded | streamed from disk while playing | fully in memory (cached) |
| Loops | yes | no (unless `.loop = true`) |
| At the same time | only one | as many as needed |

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

1. Calling `playMusic` again replaces the current music. `stopMusic()` stops
   it, `stopAll()` stops everything.
2. Music SHOULD use `.ogg` rather than `.wav`: same quality, files about ten
   times smaller.

## 11. Write an Engine Module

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

1. Put it in `R-engine/modules/<name>/src/` (with `components/`, `systems/`,
   `events/` subfolders if needed).
2. Declare it in `R-engine/CMakeLists.txt`:
   `rengine_add_module(stats SOURCES StatsModule.cpp DEPENDS ...)`.
3. Link `r-engine-stats` and add it:
   `engine.addModule<rengine::StatsModule>(true);`.
4. Override only the hooks it needs (see
   [RTD-1, Section 4.3](architecture.md#43-module-hooks)).

The module MUST NOT depend on anything in `R-type/`.

## 12. Add a Networked Entity Type

Example: a new enemy that both sides must know.

1. **Protocol.** Add the id to `rtype::net::EntityType`
   (`R-type/common/src/Protocol.hpp`) and to the registry in
   [RTNP-3, Section 13.4](protocol.md#134-entity-types).
2. **Server.** Add a `GameServer::spawnXxx()` that calls
   `spawnReplicated(type)` and adds the gameplay components (`Transform`,
   `Velocity`, `HitBox`, `Life`, `Team`...). Destroy it with
   `GameServer::destroy()` (or a `DeathEvent`).
3. **Client.** Add a `case` in `GameClient::spawn()` with its `Sprite` /
   `Animation`.

Nothing else is needed: the snapshot already carries every entity with a
`NetworkIdentity`, and an entity missing from a snapshot disappears on the
client. Adding an entity type does not change the wire format, so the
protocol `VERSION` does not change.

## 13. Security Considerations

The procedures in Sections 3 and 9 keep every gameplay decision on the
server. A procedure that lets the client create or move gameplay entities by
itself would let a modified client cheat, and MUST NOT be added.

## 14. References

- [RTD-1](architecture.md): Architecture.
- [RTD-2](ecs.md): The Entity Component System.
- [RTD-3](events.md): The Event Bus.
- [RTNP-3](protocol.md): The R-Type Network Protocol, Version 3.
