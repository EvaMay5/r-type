# Architecture

## Layers

The project is split into two layers. The game only talks to the engine; the engine
never knows about the game.

```mermaid
flowchart TB
    subgraph Game["R-Type (R-type/)"]
        Server["server/<br/>GameServer + gameplay and snapshot systems"]
        Client["client/<br/>GameClient + input, snapshot and animation systems"]
        Common["common/<br/>Protocol (packets)"]
    end

    subgraph Engine["R-Engine (R-engine/)"]
        Core["Engine<br/>main loop, owns everything"]
        ECS["ECS<br/>Registry, SparseArray, Entity"]
        Bus["EventBus"]
        Systems["Engine systems<br/>Control, Draw, Position, ..."]
        subgraph Managers
            GM["GraphicsManager"]
            IM["InputManager"]
            SM["SoundManager"]
            RM["ResourceManager"]
            NM["NetworkManager"]
        end
    end

    SFML["SFML 3<br/>graphics, window, audio"]
    Asio["Asio<br/>networking"]

    Game --> Engine
    Core --> ECS
    Core --> Bus
    Core --> Systems
    Core --> Managers
    GM --> SFML
    IM --> SFML
    SM --> SFML
    RM --> SFML
    NM --> Asio
```

| Part | Role | Code |
|---|---|---|
| **Engine** | Owns the registry, the event bus, the managers and the systems. Runs the main loop. | `R-engine/src/Engine.hpp` |
| **ECS** | Stores entities and their components. See [ECS](ecs.md). | `R-engine/src/ecs/` |
| **EventBus** | Lets parts of the code send messages to each other. See [Events](events.md). | `R-engine/src/event_bus/` |
| **GraphicsManager** | Opens the window. Collects draw commands during the frame, sorts them by `zIndex`, then draws them. | `R-engine/src/graphics/` |
| **InputManager** | Reads window events (close, key pressed, key released) and publishes them on the event bus. Also answers "is this key down?". | `R-engine/src/input/` |
| **SoundManager** | Plays short sound effects (many at the same time) and one background music. | `R-engine/src/sound/` |
| **ResourceManager** | Loads textures, sound buffers and fonts from disk once, and keeps them in a cache. | `R-engine/src/resources/` |
| **NetworkManager** | UDP socket (host / connect / send / poll received packets). See [Networking](network.md). | `R-engine/src/network/` |

## Managers vs systems

- A **manager** wraps an external library (SFML, Asio) or a global service. There is
  exactly one of each, owned by the `Engine`, and you reach it with a getter:
  `engine.getSoundManager()`, `engine.getRessourceManager()`, ...
- A **system** is game logic that runs every frame on entities that have certain
  components. Systems never call SFML directly to draw or play sounds: they ask a
  manager.

Example: `DrawSystem` does not draw anything itself. It builds a `DrawCommand` for each
entity that has a `Transform` and a `Sprite`, and gives it to the `GraphicsManager`.

## Lifecycle

```cpp
rengine::Engine engine({.title = "R-Type", .width = 800, .height = 450});
// ... create entities, register game systems, subscribe to events ...
engine.run();
```

1. **Constructor**: creates the managers, registers the default components and the
   default systems.
2. **`run()`**: calls `startup()` on every manager (this opens the window and sets the
   assets folder), then loops until `quit()` is called (for example when the window is
   closed).
3. **Destructor**: calls `shutdown()` on every manager.

`EngineConfig` options:

| Field | Default | Meaning |
|---|---|---|
| `title` | `"R-Engine"` | Window title |
| `width`, `height` | `800`, `600` | Window size in pixels |
| `tickRate` | `60` | Frame limit when `vsync` is off; loop rate when `headless` |
| `vsync` | `true` | Sync with the screen refresh rate |
| `headless` | `false` | No window, no audio, fixed `tickRate` loop (dedicated server) |
| `assetsRoot` | `"assets"` | Folder used by the `ResourceManager` |

## One frame

Each turn of the main loop does this, in this order:

```mermaid
sequenceDiagram
    participant L as Main loop
    participant IM as InputManager
    participant NM as NetworkManager
    participant SM as SoundManager
    participant S as Systems
    participant GM as GraphicsManager

    L->>IM: update() — window events → EventBus
    L->>NM: update()
    L->>SM: update() — remove finished sounds, start queued ones
    L->>GM: clear()
    L->>S: run every system, stage by stage
    L->>L: update callback (optional, passed to run())
    L->>GM: display() — sort by zIndex, draw, show
```

### System order

Systems run **stage by stage** (`PreUpdate` → `Update` → `PostUpdate` → `Render`), and
in registration order inside a stage. The game picks the stage when registering:
`engine.registerSystem(std::make_unique<MySystem>(), rengine::SystemStage::PreUpdate)`
(default: `Update`). The engine's own systems:

| # | System | Stage |
|---|---|---|
| 1 | `ControlSystem` | Update |
| 2 | `BackgroundScrollSystem` | Update |
| 3 | `PositionSystem` | Update |
| 4 | `InterpolationSystem` | Update |
| 5 | `AnimationSystem` | Update |
| 6 | `CollisionSystem` | Update |
| 7 | `LifeSystem` | Update |
| 8 | `DrawSystem` | Render |

`DrawSystem` only *queues* draw commands; the real drawing happens at the end of the
frame in `GraphicsManager::display()`. It runs last, so the picture shows the positions
of the end of the frame. The server and client add their own systems: see
[Networking](network.md#tick-order).

> **Timing:** movement is in pixels **per frame**. The gameplay runs on the headless
> server at a fixed `tickRate`, so the game speed no longer depends on the client's
> screen refresh rate.
