# Block Break (second game)

**Block Break** is a small local brick breaker, the second game built on R-Engine. It
lives in [`Block-break/`](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2/tree/main/Block-break)
and its data is in `assets/block-break/`. It only uses the engine as it is: no change in
`R-engine/` was needed, which shows the engine is not tied to R-Type.

- [Build and run](#build-and-run)
- [Controls](#controls)
- [What it uses from the engine](#what-it-uses-from-the-engine)
- [Game code](#game-code)
- [Scenes and levels](#scenes-and-levels)

---

## Build and run

It is built with the client (`RTYPE_BUILD_CLIENT=ON`, the default):

```sh
cmake --build build                  # also builds build/Block-break/block_break
./build/Block-break/block_break      # from the root of the repository (assets/)
./build/Block-break/block_break level3   # start directly on a scene, handy to test a level
```

## Controls

| Key | Action |
|---|---|
| <kbd>←</kbd> <kbd>→</kbd> (or <kbd>Q</kbd>/<kbd>A</kbd> <kbd>D</kbd>) | Move the paddle |
| <kbd>Space</kbd> (or <kbd>↑</kbd>) | Launch the ball / start / go back to the title |
| <kbd>Esc</kbd> | Quit |

You have 3 lives for the 3 levels. Where the ball lands on the paddle sets its angle.
Purple bricks take 2 hits, steel bricks take 3, and the ball speeds up a little at each
brick.

## What it uses from the engine

| Engine part | Used for |
|---|---|
| Core ECS, `Transform`, `Velocity`, `HitBox` | Every entity |
| `PositionSystem` + `KeepInWindow` | Moves everything, keeps the paddle on screen |
| `CollisionSystem` → `CollisionEvent` | Ball contacts (walls are checked by the game) |
| `LifeSystem`, `Life`, `Damages` → `DeathEvent` | Brick hit points: the ball has `Damages: 1` |
| `ResourceManager`, `GraphicsManager` (`Sprite`, `Text`) | Textures, sprite sheet rects, HUD |
| `InputManager`, `OnKeyPressed` | Paddle, launch, Esc |
| `SoundManager` | Hit sound (pitch changes for wall, paddle, brick) |
| `SceneManager` + client scene bindings | Every screen and level is a JSON scene, every entity a prefab |

## Game code

```
Block-break/src/
├── Main.cpp                 engine setup, modules, systems
├── BlockBreakBindings.cpp   JSON readers of the components, scene behaviors
├── Config.hpp, Session.hpp  constants; score and lives kept across scenes
├── components/              Paddle, Ball, Brick, Hud, Centered
├── systems/                 PaddleControlSystem, BallSystem, BrickSystem, HudSystem,
│                            CenterTextSystem
└── behaviors/               BrickGridBehavior, LevelBehavior, WaitKeyBehavior
```

- **PaddleControlSystem** (PreUpdate): sets the paddle's `Velocity` from the keys.
- **BallSystem**: holds the ball on the paddle until launch, bounces it off the walls,
  the paddle (angle from the hit position) and the bricks (along the axis of least
  overlap), and takes a life when it falls.
- **BrickSystem**: on `DeathEvent`, adds the brick's points and kills it; shows the cracks
  of damaged bricks by moving the sprite rect to column 1 or 2 of `bricks.png`.
- **HudSystem**: fills `{score}` and `{lives}` in the `Text` of entities with a `Hud`.
- **CenterTextSystem**: the engine draws a `Text` from its top-left corner; an entity
  with `"Centered": {}` is measured with its font and centered horizontally (its `x` is
  ignored). Used by the menus and the level name.

## Scenes and levels

Scenes are in `assets/block-break/scenes/`: `title` → `level1` → `level2` → `level3` →
`win`, and `gameover` when no life is left. The game adds these scene behaviors:

| Behavior | Parameters | Does |
|---|---|---|
| `brickGrid` | `origin`, `spacing`, `legend`, `rows` | Spawns one prefab per character of `rows` |
| `level` | | Emits `cleared` (no brick left) or `lost` (no life left) |
| `waitKey` | `key` (`Space`, `Enter`, `Escape`), `emit` | Emits the outcome when the key is pressed |
| `newGame` | | Resets the score and the lives |

To add a level, copy `level3.json`, draw new `rows` (`r o y g b p s` are the brick
colors, `.` is empty, 12 columns), and point the previous level's `cleared` transition
to it. A new kind of brick is a new prefab in `assets/block-break/prefabs/` and a new
letter in `legend`.
