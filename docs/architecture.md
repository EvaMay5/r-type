# RFC: R-Engine and R-Type Architecture

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-1                                  October 2026
Category: Informational

                    R-Engine and R-Type Architecture
```

## Status of This Memo

This memo describes the architecture of R-Engine and of the R-Type game built
on it. It is informational: it explains how the code is organized, it does not
define a standard. Distribution of this memo is unlimited.

## Abstract

R-Type is split into a server that runs the simulation and a client that draws
it. Both are built on R-Engine, which is one core library plus optional
modules. Each program adds only the modules it needs, so the server needs no
window, keyboard or SFML. This memo describes the layers, the module system,
the fixed-timestep loop, and the order in which systems run on each side.

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions and Terminology](#2-conventions-and-terminology)
3. [Layers](#3-layers)
4. [Engine and Modules](#4-engine-and-modules)
5. [The Main Loop](#5-the-main-loop)
6. [Server and Client](#6-server-and-client)
7. [Known Limitations](#7-known-limitations)
8. [Security Considerations](#8-security-considerations)
9. [References](#9-references)

## 1. Introduction

The goal of R-Engine is decoupling: the rendering code only needs a position
and a sprite, the physics code never sees a texture, and the network code
knows nothing about the game. The engine never knows about R-Type; R-Type only
talks to the engine through its public API.

## 2. Conventions and Terminology

The key words "MUST", "MUST NOT", "SHOULD", "SHOULD NOT" and "MAY" are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

| Term | Meaning |
|---|---|
| Core | The `r-engine-core` library: engine, ECS, event bus, gameplay systems. Has no external dependency. |
| Module | An optional engine library that wraps an external library or a service (window, sound, network...). Derives from `rengine::IModule`. |
| System | Logic that runs on every entity that has some components. See [RTD-2](ecs.md). |
| Tick | One fixed step of the simulation. 60 per second by default. |
| Frame | One turn of the main loop: zero or more ticks, then one render. |

## 3. Layers

### 3.1. Overview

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

### 3.2. Libraries

| Library | Contents | Depends on |
|---|---|---|
| `r-engine-core` | `Engine`, `IModule`, ECS, event bus, math, gameplay components and systems | nothing |
| `r-engine-network` | `NetworkManager` (one UDP socket), `Serializer` (`ByteWriter` / `ByteReader`) | core, Asio |
| `r-engine-resources` | `ResourceManager`: textures, sounds, fonts | core, SFML |
| `r-engine-graphics` | `GraphicsManager`: window, `Sprite`, `Animation`, `Interpolation`, draw systems | resources, SFML |
| `r-engine-input` | `InputManager`: keyboard, window events, `ControlSystem` | graphics, SFML |
| `r-engine-audio` | `SoundManager`: sound effects, music | resources, SFML |
| `r-type-common` | The R-Type packets (`Protocol`) and ship movement (`Movement.hpp`), shared by both sides | core, network |

### 3.3. Dependency Rules

1. The engine (`R-engine/`) MUST NOT include or link anything from `R-type/`.
2. The core MUST NOT depend on any external library.
3. A module MAY depend on the core and on other modules, never on the game.
4. Code shared by the server and the client MUST live in `r-type-common`.

With `-DRTYPE_BUILD_CLIENT=OFF`, only the core, the network module and the
server are built, and vcpkg does not install SFML.

## 4. Engine and Modules

### 4.1. Creating an Engine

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

`EngineConfig`:

| Field | Default | Meaning |
|---|---|---|
| `tickRate` | `60` | Ticks per second of the simulation. |
| `worldSize` | `1920 × 1080` | World bounds, used by `PositionSystem` and by the window's view. R-Type uses `800 × 450`. |

### 4.2. Module Contract

1. A module is a class deriving from `rengine::IModule`, built by
   `addModule<T>(args...)` as `T(engine, args...)`.
2. A module can be added only once; adding it twice throws `std::logic_error`.
3. `engine.getModule<T>()` returns the module and throws if it was not added.
   `engine.findModule<T>()` returns `nullptr` instead.
4. The module's **constructor** MUST register the components and systems it
   brings (the graphics module registers `Sprite`, `Animation`,
   `ScrollingBackground` and the draw systems; the input module registers
   `Controllable` and `ControlSystem`).
5. The constructor SHOULD check its dependencies with `getModule<T>()`.
   Modules MUST therefore be added in dependency order:
   `resources → graphics → input` and `resources → audio`.

### 4.3. Module Hooks

Hooks are called in the order the modules were added, and `shutdown()` in
reverse order. A module overrides only the hooks it needs.

| Hook | When | Used by |
|---|---|---|
| `startup()` / `shutdown()` | `run()` starts / ends | graphics opens / closes the window, network closes the socket |
| `beginFrame()` | once per loop turn, before the ticks | input reads window events, audio cleans finished sounds |
| `preTick()` | every tick, before the update callback | network receives datagrams |
| `endFrame()` | once per loop turn, after the render systems | graphics draws and displays |

### 4.4. Existing Modules

| Module | Role |
|---|---|
| `NetworkManager` | One non-blocking UDP socket (Asio). Queues received datagrams (1500-byte receive buffer, bounded queue). Knows nothing about the protocol. |
| `ResourceManager` | Loads textures, sounds and fonts once, relative to its root (`"assets"`). |
| `GraphicsManager` | Opens the window. The view always shows the whole world (`worldSize`), scaled to the window. Draws the queued commands sorted by `zIndex`. |
| `InputManager` | Window events to the event bus, and "is this key down?". Closing the window quits. |
| `SoundManager` | Sound effects and one music. |

A new capability (text, gamepad, another renderer...) SHOULD be added as a new
module in `R-engine/modules/<name>/src/`, declared with `rengine_add_module` in
`R-engine/CMakeLists.txt`. The core does not change. See
[RTD-5, Section 11](how-to.md#11-write-an-engine-module).

### 4.5. Modules and Systems

A **module** wraps an external library (SFML, Asio) or a service; there is one
of each. A **system** is logic on entities with certain components. Systems
MUST NOT call SFML directly: `DrawSystem` hands `DrawCommand`s to
`e.getModule<GraphicsManager>()`, which does the drawing.

## 5. The Main Loop

### 5.1. Fixed Timestep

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

### 5.2. System Stages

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

### 5.3. System Order

Inside a stage, systems run in registration order. The core registers
`PositionSystem → CollisionSystem → LifeSystem` first in `Update`; game
systems registered in `Update` run after them.

A system that reads the result of another system MUST be registered after it,
or in a later stage.

## 6. Server and Client

### 6.1. Roles

The server is **authoritative**: it runs every gameplay rule. The client sends
its inputs and draws what the server sends. The client never simulates
gameplay; it only moves its own ship ahead of the server and draws the others
slightly in the past (see [RTD-4, Section 6](network.md#6-hiding-lag)).

```mermaid
sequenceDiagram
    participant C as Client (60 Hz)
    participant S as Server (60 Hz)

    C->>S: Input(sequence, keys) every tick
    Note over S: PlayerInput → velocity<br/>Position / Collision / Life systems<br/>enemies spawned, dead entities destroyed
    S->>C: Snapshot(tick, ackInput, entities) every tick
    Note over C: local ship predicted<br/>other entities interpolated 100 ms behind
```

### 6.2. Server Tick

1. PreUpdate: `NetworkReceiveSystem` (connections, lobby requests, inputs
   queued in `PlayerInput`), then `PlayerControlSystem`.
2. Update: engine physics (`Position`, `Collision`, `Life`).
3. PostUpdate: `EnemySpawnSystem`, `SnapshotSystem`, `LobbySystem` (room
   states, game over).

### 6.3. Client Tick

1. PreUpdate: `InputSendSystem` (`Connect` until welcomed, then inputs and
   prediction), `NetworkReceiveSystem`, `RemoteInterpolationSystem`,
   `LobbySystem` (room requests, window title).
2. Update: `ShipAnimationSystem`.
3. Render (once per frame): the graphics module's systems.

The full tables, with the role of each system, are in
[RTD-4, Section 4](network.md#4-tick-order).

## 7. Known Limitations

1. **One room at a time.** The engine has one registry, so the server runs one
   game at a time (`Lobby::MAX_HOSTED_ROOMS = 1`; a second `RoomCreate` gets
   `RoomError(TooManyRooms)`). The lobby already handles several rooms;
   hosting more needs one world (registry and systems) per game.
2. **One thread per program.** The socket is non-blocking: `NetworkManager`
   polls Asio once per tick (`preTick()`), so the simulation never waits for a
   client. But receiving, the simulation and sending all run on the main
   thread; there is no dedicated network thread yet.

## 8. Security Considerations

The architecture keeps every gameplay decision on the server, so a modified
client cannot give itself extra lives or kill enemies by itself: it can only
send inputs. The trust model and the attacks the protocol does not prevent
(spoofing, eavesdropping) are described in
[RTNP-3, Section 12](protocol.md#12-security-considerations).

## 9. References

- [RTD-2](ecs.md): The Entity Component System.
- [RTD-3](events.md): The Event Bus.
- [RTD-4](network.md): Networking Implementation.
- [RTNP-3](protocol.md): The R-Type Network Protocol, Version 3.
- [RTD-5](how-to.md): Developer Procedures.
