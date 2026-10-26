# RFC: Networking Implementation

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-4                                  October 2026
Category: Informational
Updates: RTD-1

                    R-Type Networking Implementation
```

## Status of This Memo

This memo describes how the R-Type server and client implement the network
protocol: where the code is, in which order the network systems run, how the
lobby works, and how lag is hidden. The wire format itself is defined in
[RTNP-3](protocol.md), which takes precedence over this memo. Distribution of
this memo is unlimited.

## Abstract

R-Type uses an authoritative server over UDP (standalone Asio). The server
runs the lobby and the whole game, receives raw inputs, and sends the state of
the world to every player every tick. The client finds a room, sends its
keyboard state, and draws what the server says. It moves its own ship ahead
of time (prediction) and draws the other entities slightly in the past
(interpolation).

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions and Terminology](#2-conventions-and-terminology)
3. [Code Layout](#3-code-layout)
4. [Tick Order](#4-tick-order)
5. [Lobby](#5-lobby)
6. [Hiding Lag](#6-hiding-lag)
7. [Running](#7-running)
8. [Testing](#8-testing)
9. [Security Considerations](#9-security-considerations)
10. [References](#10-references)

## 1. Introduction

- The **server** (`r-type_server`) runs the lobby and the whole game:
  movement, collisions, enemies, damage. It has no window and no sound.
- The **client** (`r-type_client`) finds a room, sends its keyboard state,
  and draws what the server says. The server always decides.

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server
    C->>S: Connect (every 500 ms until answered)
    S->>C: Welcome(clientId)   or ServerFull
    C->>S: RoomListRequest (every 500 ms while in no room)
    S->>C: RoomList
    C->>S: RoomJoin(roomId)   or RoomCreate(maxPlayers)
    S->>C: RoomState (on every change, and every 500 ms)
    C->>S: Ready(true / false) (every 500 ms while waiting)
    Note over S: everyone ready: ships spawned,<br/>RoomState phase = InGame
    loop 60 times per second
        C->>S: Input(sequence, keys)
        S->>C: Snapshot(tick, ackInput, [netId, type, x, y]...)
    end
    Note over S: every ship destroyed:<br/>RoomState phase = Waiting
    C->>S: Disconnect (on quit, best effort)
```

## 2. Conventions and Terminology

The key words "MUST", "MUST NOT", "SHOULD", "SHOULD NOT" and "MAY" are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).
Packet names, fields and constants are those of [RTNP-3](protocol.md).

## 3. Code Layout

| Where | What |
|---|---|
| `R-engine/modules/network/src/NetworkManager` | UDP socket: `host()`, `connect()`, `send()`, `sendTo()`, `pollPacket()`. |
| `R-engine/modules/network/src/Serializer.hpp` | `ByteWriter` / `ByteReader`: little-endian read/write of integers and floats, with bounds checks. |
| `R-engine/core/src/components/NetworkIdentity.hpp` | `netId` + `type` of a replicated entity. Same `netId` on the server and every client. |
| `R-engine/modules/graphics/src/components/Interpolation.hpp`, `systems/InterpolationSystem.hpp` | Moves a `Transform` towards the last received position. |
| `R-type/common/src/Protocol.*` | The R-Type packets: ids, constants, `encode()` / `decode*()`. |
| `R-type/common/src/Movement.hpp` | `applyMove()`: ship movement, shared by the server and the client's prediction. |
| `R-type/server/src/` | `GameServer` (clients, spawning), `Lobby` (rooms) and the server systems. |
| `R-type/client/src/` | `GameClient` (connection, room, `netId` → entity, assets) and the client systems. |

Rules:

1. Every packet MUST be built with `encode()` and read with a `decode*()`
   function from `Protocol.cpp`. Code MUST NOT `memcpy` a struct onto the
   wire.
2. A change to a packet MUST update `Protocol.*`, `ProtocolTests` and
   [RTNP-3](protocol.md) in the same pull request, and bump `VERSION` if the
   wire format changes.
3. The engine's network module MUST stay protocol-agnostic: it moves bytes,
   the game gives them meaning.

## 4. Tick Order

The engine runs systems by stage, then in registration order inside a stage
(see [RTD-1, Section 5](architecture.md#5-the-main-loop)).

### 4.1. Server

Headless: the network module only, fixed 60 Hz.

| Stage | System | Role |
|---|---|---|
| PreUpdate | `NetworkReceiveSystem` | Connections, disconnections, timeouts; lobby requests to `Lobby`; queues each client's inputs in its ship's `PlayerInput`. |
| PreUpdate | `PlayerControlSystem` | Applies one queued input per tick: `PlayerInput` → `Velocity`; fires a missile on a Shoot press. |
| Update | engine: `PositionSystem`, `CollisionSystem`, `LifeSystem` | Physics and damage. |
| PostUpdate | `EnemySpawnSystem` | During a game: spawns enemies, destroys those that left the screen. |
| PostUpdate | `SnapshotSystem` | Sends every `NetworkIdentity` + `Transform` to each in-game client, with the last input applied for it. |
| PostUpdate | `LobbySystem` | Drops members that left, ends the game when every ship is destroyed, sends room states every 500 ms. |

### 4.2. Client

Every module.

| Stage | System | Role |
|---|---|---|
| PreUpdate | `InputSendSystem` | Sends `Connect` until welcomed, then (in game) the keys 60 times per second, and predicts the local ship with them. |
| PreUpdate | `NetworkReceiveSystem` | Welcome, lobby packets, snapshots: corrects the local ship, stores the positions of the other entities. |
| PreUpdate | `RemoteInterpolationSystem` | Spawns, moves and destroys the other entities on the render clock. |
| PreUpdate | `LobbySystem` | Repeats the lobby request of the current step every 500 ms; window title. |
| Update | `ShipAnimationSystem` | Ship tilt from its last vertical move. |
| Render | graphics: `InterpolationSystem`, `AnimationSystem`, `DrawSystem`... | Puts each `Transform` on its `Interpolation` target, animations, draw. |

The order on the server is REQUIRED for prediction (Section 6.1): inputs are
applied in PreUpdate, ships move in Update, and snapshots are sent in
PostUpdate.

## 5. Lobby

Up to 16 clients can be connected; a room holds up to 4 players. The server
hosts **one room at a time** (`Lobby::MAX_HOSTED_ROOMS`, see
[RTD-1, Section 7](architecture.md#7-known-limitations)).

1. With no room, the client asks for the list. It joins the first waiting
   room that has a free slot, or creates one if there is none.
2. In the room, **Enter** toggles ready. When every member is ready, the
   server spawns one ship per slot and the room goes `InGame`; each member's
   `shipNetId` tells the client which ship is its own.
3. When every ship is destroyed, the room goes back to `Waiting` with nobody
   ready, and the world is cleared.

The owner is the lowest remaining `clientId` when the owner leaves. A member
leaving mid-game loses its ship; the game goes on for the others.

There is no reliability layer. Both sides *repeat state* instead of resending
messages, and every request is idempotent. The exact rules are in
[RTNP-3, Sections 8 and 10](protocol.md#8-lobby-behavior).

## 6. Hiding Lag

Without help, the local ship would only move after a round trip to the
server, and the other entities would stutter whenever a snapshot arrives a
bit early or late.

### 6.1. Prediction (Local Ship)

`InputSendSystem` sends one input per server tick and moves the ship right
away with `rtype::applyMove()` (`R-type/common/src/Movement.hpp`), the same
movement the server computes. Inputs are kept until a snapshot's `ackInput`
covers them. On each snapshot, `GameClient::reconcile()` takes the server
position and replays the inputs still pending. When client and server agree
(almost always), nothing visible happens.

Any change to how a ship moves MUST be made in `applyMove()`, so that both
sides keep the same movement. Otherwise the client mispredicts and is
corrected all the time.

### 6.2. Interpolation (Other Entities)

Entities are drawn `GameClient::INTERPOLATION_DELAY` (100 ms) in the past,
between the two snapshots around that time, so there is always a next
position to move towards. They also appear and disappear on that clock.

## 7. Running

```sh
./build/R-type/r-type_server [port]          # default 4242
./build/R-type/r-type_client [host] [port]   # default 127.0.0.1 4242
```

The client MUST be started from the root of the repository (for `assets/`).
Each player presses **Enter** when ready; **Escape** quits.

## 8. Testing

```sh
cd build && ctest --output-on-failure
```

| Test | What it covers |
|---|---|
| `ProtocolTests` | The `Serializer`, header checks, every packet round-trip, every truncation, forged counts. |
| `IntegrationTests` | A real server and two scripted clients on loopback: connect, room create / join, ready, game, inputs, snapshots matching `ackInput` (prediction), missiles, enemies, game over, a player leaving. |

To try a bad network on Linux:

```sh
sudo tc qdisc add dev lo root netem loss 5% delay 50ms reorder 10%
sudo tc qdisc del dev lo root    # afterwards
```

## 9. Security Considerations

The server trusts nothing from the client except its keys: every gameplay
decision is made on the server. Every received datagram goes through the
bounds-checked `ByteReader`, and malformed packets are dropped without
changing any state. The protocol has no authentication or encryption; see
[RTNP-3, Section 12](protocol.md#12-security-considerations) for the
consequences.

## 10. References

- [RTNP-3](protocol.md): The R-Type Network Protocol, Version 3 (normative).
- [RTD-1](architecture.md): Architecture.
- [RTD-5, Section 12](how-to.md#12-add-a-networked-entity-type): Adding a
  networked entity type.
