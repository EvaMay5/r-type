# Architecture

R-Type is split into a server that runs the simulation and a client that draws
it. Both are built on R-Engine, which is one core library plus optional
modules. Each program adds only the modules it needs, so the server needs no
window, keyboard or SFML.

The goal is decoupling: the rendering code only needs a position and a
sprite, the physics code never sees a texture, and the network code knows
nothing about the game. The engine never knows about R-Type; R-Type only talks
to the engine through its public API.

| Term | Meaning |
|---|---|
| Core | The `r-engine-core` library: engine, ECS, event bus, gameplay systems. Has no external dependency. |
| Module | An optional engine library that wraps an external library or a service (window, sound, network...). Derives from `rengine::IModule`. |
| System | Logic that runs on every entity that has some components. See [ECS](ecs.md). |
| Tick | One fixed step of the simulation. 60 per second by default. |
| Frame | One turn of the main loop: zero or more ticks, then one render. |

## Layers

```mermaid
flowchart TB
    subgraph Game["R-Type (R-type/)"]
        Server["r-type_server<br/>GameServer, Lobby"]
        Client["r-type_client<br/>GameClient"]
        Common["r-type-common<br/>Protocol, Movement"]
    end

    subgraph Engine["R-Engine (R-engine/)"]
        Core["r-engine-core<br/>Engine, IModule, ECS, EventBus,<br/>Position / Collision / Life"]
        Net["r-engine-network<br/>NetworkManager"]
        Res["r-engine-resources<br/>ResourceManager"]
        Gfx["r-engine-graphics<br/>GraphicsManager"]
        In["r-engine-input<br/>InputManager"]
        Audio["r-engine-audio<br/>SoundManager"]
    end

    Server --> Common
    Client --> Common
    Client --> Gfx
    Client --> In
    Client --> Audio
    Common --> Core
    Common --> Net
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
| `r-engine-network` | `NetworkManager` (one UDP socket), `Serializer` (`ByteWriter` / `ByteReader`) | core, Asio |
| `r-engine-resources` | `ResourceManager`: textures, sounds, fonts | core, SFML |
| `r-engine-graphics` | `GraphicsManager`: window, `Sprite`, `Animation`, `Interpolation`, draw systems | resources, SFML |
| `r-engine-input` | `InputManager`: keyboard, window events, `ControlSystem` | graphics, SFML |
| `r-engine-audio` | `SoundManager`: sound effects, music | resources, SFML |
| `r-type-common` | The R-Type packets (`Protocol`) and ship movement (`Movement.hpp`), shared by both sides | core, network |

Dependency rules:

- The engine (`R-engine/`) never includes or links anything from `R-type/`.
- The core does not depend on any external library.
- A module can depend on the core and on other modules, never on the game.
- Code shared by the server and the client goes in `r-type-common`.

With `-DRTYPE_BUILD_CLIENT=OFF`, only the core, the network module and the
server are built, and vcpkg does not install SFML.

## Engine and modules

### Creating an engine

```cpp
rengine::Engine engine({.tickRate = 60, .worldSize = {800, 450}});

// Server: headless
engine.addModule<rengine::NetworkManager>();

// Client: everything
engine.addModule<rengine::NetworkManager>();
engine.addModule<rengine::ResourceManager>("assets");
engine.addModule<rengine::GraphicsManager>(rengine::WindowConfig{.title = "R-Type", .width = 1600, .height = 900});
engine.addModule<rengine::InputManager>();
engine.addModule<rengine::SoundManager>();

engine.run([](rengine::Engine &e) { /* game code, every tick */ });
```

| `EngineConfig` field | Default | Meaning |
|---|---|---|
| `tickRate` | `60` | Ticks per second of the simulation. |
| `worldSize` | `1920 × 1080` | World bounds, used by `PositionSystem` and by the window's view. R-Type uses `800 × 450`. |

### How modules work

- A module is a class deriving from `rengine::IModule`, built by
  `addModule<T>(args...)` as `T(engine, args...)`.
- A module can be added only once; adding it twice throws `std::logic_error`.
- `engine.getModule<T>()` returns the module and throws if it was not added.
  `engine.findModule<T>()` returns `nullptr` instead.
- The module's **constructor** registers the components and systems it brings
  (the graphics module registers `Sprite`, `Animation`, `ScrollingBackground`
  and the draw systems; the input module registers `Controllable` and
  `ControlSystem`).
- The constructor checks its dependencies with `getModule<T>()`, so modules
  must be added in dependency order: `resources → graphics → input` and
  `resources → audio`.

### Module hooks

Hooks are called in the order the modules were added, and `shutdown()` in
reverse order. A module overrides only the hooks it needs.

| Hook | When | Used by |
|---|---|---|
| `startup()` / `shutdown()` | `run()` starts / ends | graphics opens / closes the window, network closes the socket |
| `beginFrame()` | once per loop turn, before the ticks | input reads window events, audio cleans finished sounds |
| `preTick()` | every tick, before the update callback | network receives datagrams |
| `endFrame()` | once per loop turn, after the render systems | graphics draws and displays |

### Existing modules

| Module | Role |
|---|---|
| `NetworkManager` | One non-blocking UDP socket (Asio). Queues received datagrams (1500-byte receive buffer, bounded queue). Knows nothing about the protocol. |
| `ResourceManager` | Loads textures, sounds and fonts once, relative to its root (`"assets"`). |
| `GraphicsManager` | Opens the window. The view always shows the whole world (`worldSize`), scaled to the window. Draws the queued commands sorted by `zIndex`. |
| `InputManager` | Window events to the event bus, and "is this key down?". Closing the window quits. |
| `SoundManager` | Sound effects and one music. |

A new capability (text, gamepad, another renderer...) is added as a new module
in `R-engine/modules/<name>/src/`, declared with `rengine_add_module` in
`R-engine/CMakeLists.txt`. The core does not change. See
[Write an engine module](how-to.md#write-an-engine-module).

### Modules vs systems

A **module** wraps an external library (SFML, Asio) or a service; there is one
of each. A **system** is logic on entities with certain components. Systems
never call SFML directly: `DrawSystem` hands `DrawCommand`s to
`e.getModule<GraphicsManager>()`, which does the drawing.

## The main loop

### Fixed timestep

`run()` uses a **fixed timestep**: whatever the frame rate, the update systems
run exactly `tickRate` times per second. Between two ticks the loop sleeps
instead of spinning.

```mermaid
sequenceDiagram
    participant L as Engine::run
    participant M as Modules
    participant S as Systems

    L->>M: beginFrame() — input events, sounds
    loop while a tick is due
        L->>M: preTick() — network receive
        L->>L: update callback — game code
        L->>S: PreUpdate, Update, PostUpdate systems
    end
    L->>S: Render systems — background, interpolation, animation, draw
    L->>M: endFrame() — present the frame
    L->>L: sleep until the next tick
```

When the loop ends, the engine publishes `EngineStopping` while the modules
are still running (so the client can still send `Disconnect`), then shuts the
modules down.

Velocities are in pixels **per tick**. At 60 ticks per second, the game speed
does not depend on the screen refresh rate.

### System stages

```cpp
engine.registerSystem(std::make_unique<MySystem>());                                 // Update
engine.registerSystem(std::make_unique<MyInputSystem>(), rengine::SystemStage::PreUpdate);
engine.registerSystem(std::make_unique<MyDrawingSystem>(), rengine::SystemStage::Render);
```

| Stage | Runs | Examples |
|---|---|---|
| `PreUpdate` | every tick, after the update callback | `NetworkReceiveSystem`, `PlayerControlSystem`, `InputSendSystem` |
| `Update` (default) | every tick | `PositionSystem`, `CollisionSystem`, `LifeSystem` |
| `PostUpdate` | every tick | `EnemySpawnSystem`, `SnapshotSystem`, `LobbySystem` |
| `Render` | once per frame, before `endFrame()` | `BackgroundScrollSystem`, `InterpolationSystem`, `AnimationSystem`, `DrawSystem` |

### System order

Inside a stage, systems run in registration order. The core registers
`PositionSystem → CollisionSystem → LifeSystem` first in `Update`; game
systems registered in `Update` run after them.

A system that reads the result of another system must be registered after it,
or in a later stage.

## Server and client

The server is **authoritative**: it runs every gameplay rule. The client sends
its inputs and draws what the server sends. The client never simulates
gameplay; it only moves its own ship ahead of the server and draws the others
slightly in the past (see [Hiding lag](network.md#hiding-lag)).

```mermaid
sequenceDiagram
    participant C as Client (60 Hz)
    participant S as Server (60 Hz)

    C->>S: Input(sequence, keys) every tick
    Note over S: PlayerInput → velocity<br/>Position / Collision / Life systems<br/>enemies spawned, dead entities destroyed
    S->>C: Snapshot(tick, ackInput, entities) every tick
    Note over C: local ship predicted<br/>other entities interpolated 100 ms behind
```

**Server tick:**

1. PreUpdate: `NetworkReceiveSystem` (connections, lobby requests, inputs
   queued in `PlayerInput`), then `PlayerControlSystem`.
2. Update: engine physics (`Position`, `Collision`, `Life`).
3. PostUpdate: `EnemySpawnSystem`, `SnapshotSystem`, `LobbySystem` (room
   states, game over).

**Client tick:**

1. PreUpdate: `InputSendSystem` (`Connect` until welcomed, then inputs and
   prediction), `NetworkReceiveSystem`, `RemoteInterpolationSystem`,
   `LobbySystem` (room requests, window title).
2. Update: `ShipAnimationSystem`.
3. Render (once per frame): the graphics module's systems.

The full tables, with the role of each system, are in
[Networking: tick order](network.md#tick-order).

## Known limitations

- **One room at a time.** The engine has one registry, so the server runs one
  game at a time (`Lobby::MAX_HOSTED_ROOMS = 1`; a second `RoomCreate` gets
  `RoomError(TooManyRooms)`). The lobby already handles several rooms;
  hosting more needs one world (registry and systems) per game.
- **One thread per program.** The socket is non-blocking: `NetworkManager`
  polls Asio once per tick (`preTick()`), so the simulation never waits for a
  client. But receiving, the simulation and sending all run on the main
  thread; there is no dedicated network thread yet.
