# Architecture

## Layers

The game is split into a **server** (the simulation) and a **client** (the renderer). They
talk over UDP with the [R-Type Network Protocol](network.md).

The engine is **one core plus optional modules**. Each program adds only the modules it
needs: the server adds the network module and nothing else, so it needs no screen,
keyboard or SFML.

```mermaid
flowchart TB
    subgraph Game["R-Type (R-type/)"]
        Server["r-type_server<br/>Server, Lobby, Game"]
        Client["r-type_client<br/>Client, WorldMirror, EntityFactory"]
        Common["common/GameConstants.hpp"]
    end

    Protocol["r-protocol<br/>RTNP v1 (R-protocol/)"]

    subgraph Engine["R-Engine (R-engine/)"]
        Core["r-engine-core<br/>Engine, IModule, ECS, EventBus,<br/>Position / Collision / Life"]
        Net["r-engine-network<br/>NetworkManager"]
        Res["r-engine-resources<br/>ResourceManager"]
        Gfx["r-engine-graphics<br/>GraphicsManager"]
        In["r-engine-input<br/>InputManager"]
        Audio["r-engine-audio<br/>SoundManager"]
    end

    Server --> Core
    Server --> Net
    Server --> Protocol
    Client --> Net
    Client --> Gfx
    Client --> In
    Client --> Audio
    Client --> Protocol
    Net --> Core
    Res --> Core
    Gfx --> Res
    In --> Gfx
    Audio --> Res
    Net --> Asio["Asio"]
    Res --> SFML["SFML 3"]
```

| Library | Contents | Depends on |
|---|---|---|
| `r-engine-core` | `Engine`, `IModule`, ECS, event bus, math, gameplay components and systems | nothing |
| `r-engine-network` | `NetworkManager`: one UDP socket | core, Asio |
| `r-engine-resources` | `ResourceManager`: textures, sounds, fonts | core, SFML |
| `r-engine-graphics` | `GraphicsManager`: window, `Sprite`, `Animation`, draw systems | resources, SFML |
| `r-engine-input` | `InputManager`: keyboard, window events, `ControlSystem` | graphics, SFML |
| `r-engine-audio` | `SoundManager`: sound effects, music | resources, SFML |
| `r-protocol` | RTNP v1: encoding, messages, validation, reliability. Shared by both sides. | standard library |

With `-DRTYPE_BUILD_CLIENT=OFF` only the core, network and protocol are built, and vcpkg
does not even install SFML.

## Engine and modules

```cpp
rengine::Engine engine({.tickRate = 60, .worldSize = {1920, 1080}});

// Server: headless
engine.addModule<rengine::NetworkManager>();

// Client: everything
engine.addModule<rengine::NetworkManager>();
engine.addModule<rengine::ResourceManager>("assets");
engine.addModule<rengine::GraphicsManager>(rengine::WindowConfig{.title = "R-Type", .width = 1280, .height = 720});
engine.addModule<rengine::InputManager>();
engine.addModule<rengine::SoundManager>();

engine.run([](rengine::Engine &e) { /* game code, every tick */ });
```

A module is a class deriving from `rengine::IModule`, built by
`addModule<T>(args...)` as `T(engine, args...)`. Use it from anywhere with
`engine.getModule<T>()` (throws if it was not added) or `engine.findModule<T>()`
(`nullptr` instead).

- **Its constructor** registers what the module brings: the graphics module registers
  `Sprite`, `Animation`, `ScrollingBackground` and the draw systems; the input module
  registers `Controllable` and `ControlSystem`. Dependencies are checked there too: the
  input module needs the graphics module (window events), so add modules in dependency
  order (`resources → graphics → input`, `resources → audio`).
- **Hooks** are called in the order modules were added (shutdown in reverse):

| Hook | When | Used by |
|---|---|---|
| `startup()` / `shutdown()` | `run()` starts / ends | graphics opens / closes the window, network closes the socket |
| `beginFrame()` | once per loop turn, before the ticks | input reads window events, audio cleans finished sounds |
| `preTick()` | every tick, before the update callback | network receives datagrams |
| `endFrame()` | once per loop turn, after the frame systems | graphics draws and displays |

To add a new capability (a font/text module, gamepad, a different renderer...), write a new
module in `R-engine/modules/<name>/src/` and add it with `rengine_add_module` in
`R-engine/CMakeLists.txt`: the core does not change.

| Module | Role |
|---|---|
| **NetworkManager** | One non-blocking UDP socket (Asio). Queues received datagrams (fixed 1500-byte receive buffer, bounded queue). Knows nothing about the protocol. |
| **ResourceManager** | Loads textures, sounds and fonts once, relative to its root (`"assets"`). |
| **GraphicsManager** | Opens the window. The view always shows the whole world (`worldSize`), scaled to the window. Draws the queued commands sorted by `zIndex`. |
| **InputManager** | Window events → event bus, and "is this key down?". Closing the window quits. |
| **SoundManager** | Sound effects and one music. |

`EngineConfig`:

| Field | Default | Meaning |
|---|---|---|
| `tickRate` | `60` | Ticks per second of the simulation |
| `worldSize` | `1920 × 1080` | World bounds (used by `PositionSystem`, and by the window's view) |

## The loop

`run()` uses a **fixed timestep**: whatever the frame rate, the tick systems run exactly
`tickRate` times per second, and between two ticks the loop sleeps instead of spinning.

```mermaid
sequenceDiagram
    participant L as Engine::run
    participant M as Modules
    participant S as Systems

    L->>M: beginFrame() — input events, sounds
    loop while a tick is due
        L->>M: preTick() — network receive
        L->>L: update callback — game code
        L->>S: Tick systems, in registration order
    end
    L->>S: Frame systems — background, animation, draw
    L->>M: endFrame() — present the frame
    L->>L: sleep until the next tick
```

When the loop ends, the engine publishes `EngineStopping` (modules are still running, so
the client can send DISCONNECT), then shuts the modules down.

### Systems

```cpp
engine.registerSystem(std::make_unique<MySystem>());                               // Tick
engine.registerSystem(std::make_unique<MyDrawingSystem>(), rengine::SystemStage::Frame);
```

| Stage | Runs | Examples |
|---|---|---|
| `Tick` (default) | every tick, after the update callback | `PositionSystem`, `CollisionSystem`, `LifeSystem` |
| `Frame` | once per frame, before `endFrame()` | `BackgroundScrollSystem`, `AnimationSystem`, `DrawSystem` |

Order: core tick systems `Position → Collision → Life`, then the ones registered by modules
and the game, in registration order.

> **Units:** velocities are in pixels **per tick**. At 60 ticks/s the speed no longer
> depends on the screen refresh rate.

A **module** wraps an external library (SFML, Asio) or a service; there is one of each. A
**system** is logic on entities with certain components; systems never call SFML
directly (`DrawSystem` hands `DrawCommand`s to `e.getModule<GraphicsManager>()`).

## Server and client

```mermaid
sequenceDiagram
    participant C as Client (60 Hz)
    participant S as Server (60 Hz)

    C->>S: PLAYER_INPUT (buttons, last 8 inputs) every tick
    Note over S: inputs → ShipControl → velocity<br/>Position / Collision / Life systems<br/>deaths → ENTITY_DESTROY, scores → PLAYER_STATUS
    S->>C: WORLD_SNAPSHOT every 2 ticks (30 Hz)
    Note over C: WorldMirror creates / updates entities<br/>PositionSystem extrapolates between snapshots
```

**Server tick** (`Server::tick`, before the systems): receive and validate datagrams →
deliver messages to the `Lobby` → `Lobby::update` (loading timeout, game over) →
`Game::update` (deaths, snapshots, inputs → `ShipControlSystem`, respawns, waves) →
session upkeep (timeouts, resends, acks, pings) → send.

**Client tick** (`Client::tick`): `ServerConnection::update` → handle messages (lobby,
snapshots, destroys...) → send PLAYER_INPUT and predict the local ship with it. The client
never simulates gameplay: it only moves its own ship ahead of the server (see
[Networking](network.md#lag)), and the other entities with their last known velocity
until the next snapshot, for at most 250 ms.

### One room for now

The engine has one registry, so the server runs **one game at a time**
(`Lobby::MAX_HOSTED_ROOMS = 1`; a second ROOM_CREATE gets ERROR TOO_MANY_ROOMS). The lobby
already handles several rooms; hosting more needs one world (registry + systems) per game.
