# Architecture

## Layers

The project is split into two layers. The game only talks to the engine; the engine
never knows about the game.

```mermaid
flowchart TB
    subgraph Game["R-Type (R-type/)"]
        Common["common/<br/>ids, messages, replicated components"]
        Server["server/<br/>game rules (headless)"]
        Client["client/<br/>archetypes: sprites, sounds"]
    end

    subgraph Engine["R-Engine (R-engine/)"]
        Core["Engine<br/>fixed-timestep loop, owns everything"]
        ECS["ECS<br/>Registry, SparseArray, Entity"]
        Bus["EventBus"]
        Systems["Engine systems<br/>Control, Position, Collision, Life, Draw, ..."]
        subgraph Managers
            GM["GraphicsManager"]
            IM["InputManager"]
            SM["SoundManager"]
            RM["ResourceManager"]
        end
        subgraph Network
            NS["NetServer / NetClient"]
            REP["Replication"]
            MR["MessageRegistry"]
        end
    end

    SFML["SFML 3<br/>graphics, window, audio"]
    Asio["Asio<br/>UDP, I/O thread"]

    Game --> Engine
    Core --> ECS
    Core --> Bus
    Core --> Systems
    Core --> Managers
    Core --> Network
    GM --> SFML
    IM --> SFML
    SM --> SFML
    RM --> SFML
    NS --> Asio
```

| Part | Role | Code |
|---|---|---|
| **Engine** | Owns the registry, the event bus, the managers, the network and the systems. Runs the main loop. | `R-engine/src/Engine.hpp` |
| **ECS** | Stores entities and their components. See [ECS](ecs.md). | `R-engine/src/ecs/` |
| **EventBus** | Lets parts of the code send messages to each other. See [Events](events.md). | `R-engine/src/event_bus/` |
| **GraphicsManager** | Opens the window (not when headless). Collects draw commands during the frame, sorts them by `zIndex`, then draws them. The window always shows the whole world (`worldSize`). | `R-engine/src/graphics/` |
| **InputManager** | Reads window events and publishes them on the event bus. Maps keys to **actions** (`bind`). | `R-engine/src/input/` |
| **SoundManager** | Plays short sound effects (many at the same time) and one background music. | `R-engine/src/sound/` |
| **ResourceManager** | Loads textures, sound buffers and fonts from `assetsRoot` once, and keeps them in a cache. | `R-engine/src/resources/` |
| **NetServer / NetClient** | Sessions, reliability, input sync and entity replication over UDP. See [Networking](network.md). | `R-engine/src/network/` |

## Managers vs systems

- A **manager** wraps an external library (SFML, Asio) or a global service. There is
  exactly one of each, owned by the `Engine`, and you reach it with a getter:
  `engine.getSoundManager()`, `engine.getResourceManager()`, ...
- A **system** is logic that runs every tick (or every frame, for display) on entities
  that have certain components. Systems never call SFML directly to draw or play sounds: they ask a
  manager.

Example: `DrawSystem` does not draw anything itself. It builds a `DrawCommand` for each
entity that has a `Transform` and a `Sprite`, and gives it to the `GraphicsManager`.

## Lifecycle

```cpp
rengine::Engine engine({.title = "R-Type", .width = 1280, .height = 720, .worldSize = {800, 450}});
// ... register components, systems, archetypes, messages; subscribe to events ...
engine.getNetClient().connect("127.0.0.1", "4242", "Alice");  // or getNetServer().listen(4242)
engine.run();
```

1. **Constructor**: creates the managers and the network, registers the default
   components and the default systems.
2. **`run()`**: calls `startup()` on the managers (this opens the window unless
   `headless`), then loops until `quit()` is called (window closed, Ctrl-C on the
   server...). When the loop ends it disconnects from the network and shuts the
   managers down.

`EngineConfig` options:

| Field | Default | Meaning |
|---|---|---|
| `title` | `"R-Engine"` | Window title |
| `width`, `height` | `800`, `600` | Window size in pixels |
| `tickRate` | `60` | Gameplay ticks per second |
| `vsync` | `true` | Sync with the screen refresh rate (else the frame rate is capped to `tickRate`) |
| `assetsRoot` | `"assets"` | Folder used by the `ResourceManager` |
| `headless` | `false` | No window, input, audio or drawing: for a dedicated server |
| `worldSize` | `800 × 600` | Size of the game world, the same on every machine |
| `gameId` | `0` | Client and server must match, or the connection is refused |
| `snapshotRate` | `30` | Snapshots per second sent by a server |
| `interpolationDelay` | `100 ms` | How far in the past a client shows replicated entities |

## One loop turn

Gameplay runs in **fixed ticks**, drawing runs once per **frame**, so game speed never
depends on the CPU or the screen:

```mermaid
sequenceDiagram
    participant L as Main loop
    participant IM as InputManager
    participant T as Tick (0..n times)
    participant F as Frame
    L->>IM: update() — window events → EventBus
    loop while a tick is due
        L->>T: network receive → update callback → tick systems → destroyed entities flushed → network send
    end
    L->>F: sound update, clear, frame systems, display (skipped when headless)
```

If the machine falls behind, at most 5 ticks are run in a row: the game slows down
instead of freezing. A headless engine sleeps until the next tick.

### System order

Systems run in the order they were registered, in their stage. The engine registers its
own first, then the game adds its own with `engine.registerSystem(system, stage)`:

| Stage | # | System | Registered by |
|---|---|---|---|
| Tick | 1 | `LocalInputSystem` (not when headless) | Engine |
| Tick | 2 | `ControlSystem` | Engine |
| Tick | 3 | `PositionSystem` | Engine |
| Tick | 4 | `CollisionSystem` | Engine |
| Tick | 5 | `LifeSystem` | Engine |
| Tick | 6+ | `WeaponSystem`, `EnemySystem` | Server (`ServerGame`) |
| Frame | 1 | `BackgroundScrollSystem` | Engine |
| Frame | 2 | `InterpolationSystem` | Engine |
| Frame | 3 | `AnimationSystem` | Engine |
| Frame | 4 | `DrawSystem` | Engine |
| Frame | 5 | `ShipAnimationSystem` | Client |

Frame systems are not registered at all on a headless engine.

> **Units:** velocities are in world units (pixels) **per tick**.
