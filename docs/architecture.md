# Architecture

## Layers

The game is split into a **server** (the simulation) and a **client** (the renderer). They
talk over UDP with the [R-Type protocol](network.md).

The engine is **one core plus optional modules**. Each program adds only the modules it
needs: the server adds the network module and nothing else, so it needs no screen,
keyboard or SFML.

```mermaid
flowchart TB
    subgraph Game["R-Type (R-type/)"]
        Server["r-type_server<br/>GameServer, Lobby, World per room"]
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
        Script["r-engine-scripting<br/>ScriptManager"]
        ScriptClient["r-engine-scripting-client<br/>Lua bindings of the SFML modules"]
        Scene["r-engine-scene<br/>SceneManager"]
        SceneClient["r-engine-scene-client<br/>scene readers of the SFML modules"]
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
    Script --> Core
    ScriptClient --> Script
    ScriptClient --> Gfx
    ScriptClient --> In
    ScriptClient --> Audio
    Server --> Scene
    Client --> SceneClient
    Scene --> Core
    SceneClient --> Scene
    SceneClient --> Gfx
    SceneClient --> Audio
    Scene --> Json["nlohmann-json"]
    Script --> Lua["Lua, sol2"]
    Net --> Asio["Asio"]
    Res --> SFML["SFML 3"]
```

| Library | Contents | Depends on |
|---|---|---|
| `r-engine-core` | `Engine`, `IModule`, ECS, event bus, math, gameplay components and systems | nothing |
| `r-engine-network` | `NetworkManager`: one UDP socket; `Serializer` (`ByteWriter` / `ByteReader`) | core, Asio |
| `r-engine-resources` | `ResourceManager`: textures, sounds, fonts | core, SFML |
| `r-engine-graphics` | `GraphicsManager`: window, `Sprite`, `Animation`, `Interpolation`, draw systems, colorblind filter `ColorBlindFilter` (see [Accessibility](accessibility.md)) | resources, SFML |
| `r-engine-input` | `InputManager`: keyboard, window events, `ControlSystem` | graphics, SFML |
| `r-engine-audio` | `SoundManager`: sound effects, music | resources, SFML |
| `r-engine-scripting` | `ScriptManager`: Lua scripts, `Script` component, `ScriptSystem` (see [Scripting](scripting.md)) | core, Lua, sol2 |
| `r-engine-scripting-client` | `bindClientModules`: exposes input, audio and sprites to Lua | scripting, graphics, input, audio |
| `r-engine-scene` | `SceneManager`: JSON scenes and prefabs, `ISceneBehavior`, `SceneOwned`, `SceneChanged` (see [Scenes](scenes.md)) | core, nlohmann-json |
| `r-engine-scene-client` | `registerClientSceneBindings`: `Sprite`, `ScrollingBackground` readers and the `music` behavior | scene, graphics, audio |
| `r-type-common` | The R-Type packets (`Protocol`) and ship movement (`Movement.hpp`), shared by both sides | core, network |

With `-DRTYPE_BUILD_CLIENT=OFF` only the core, network, scripting and the server are built, and vcpkg
does not even install SFML.

## Engine and modules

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

`run()` owns the loop. An engine that another one drives (a room's world on the server)
is never `run()`: its owner calls `engine.step()` to run exactly one tick (module
`preTick()`, then the PreUpdate, Update and PostUpdate systems).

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
| `endFrame()` | once per loop turn, after the render systems | graphics draws (through the colorblind filter when it is on) and displays |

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
| **ScriptManager** | Lua state, loads and runs scripts relative to its root (`"assets/scripts"`), runs the `Script` of each entity every tick. |

`EngineConfig`:

| Field | Default | Meaning |
|---|---|---|
| `tickRate` | `60` | Ticks per second of the simulation |
| `worldSize` | `1920 × 1080` | World bounds (used by `PositionSystem`, and by the window's view) |

## The loop

`run()` uses a **fixed timestep**: whatever the frame rate, the update systems run exactly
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
        L->>S: PreUpdate, Update, PostUpdate systems
    end
    L->>S: Render systems — background, interpolation, animation, draw
    L->>M: endFrame() — present the frame
    L->>L: sleep until the next tick
```

When the loop ends, the engine publishes `EngineStopping` (modules are still running, so
the client can send DISCONNECT), then shuts the modules down.

### Systems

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

Inside a stage, systems run in registration order (the core's `Position → Collision →
Life` first in `Update`).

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

    C->>S: Input(sequence, keys) every tick
    Note over S: PlayerInput → velocity<br/>Position / Collision / Life systems<br/>enemies spawned, dead entities destroyed
    S->>C: Snapshot(tick, ackInput, entities) every tick
    Note over C: local ship predicted<br/>other entities interpolated 100 ms behind
```

**Server tick:** main engine: PreUpdate `NetworkReceiveSystem` (connections, lobby
requests, inputs forwarded to the room's world) → PostUpdate `LobbySystem` (room states,
then one `Engine::step()` per room). Each room's world: PreUpdate `PlayerControlSystem`,
`ScriptSystem` → Update: engine physics → PostUpdate `EffectSystem` (explosions,
lifetimes) → `SnapshotSystem` (to that room's players only).

**Client tick:** PreUpdate `InputSendSystem` (Connect until welcomed, then inputs and
prediction) → `NetworkReceiveSystem` → `RemoteInterpolationSystem` → `LobbySystem` (main menu,
room requests, window title) → Update `ShipAnimationSystem`. The client never simulates
gameplay: it only moves its own ship ahead of the server and draws the others slightly in
the past (see [Networking](network.md#lag)).

### One world per room

Every room owns a `World` (`R-type/server/src/World.*`): its own `rengine::Engine` with a
registry, a `SceneManager`, a `ScriptManager` and the game systems, so up to 8 games
(`Lobby::MAX_HOSTED_ROOMS`) run side by side without sharing entities, net IDs, scenes or
Lua globals. The main engine holds the `NetworkManager`, `GameServer` (clients) and
`Lobby`; its `LobbySystem` calls `Engine::step()` on every world once per tick.
