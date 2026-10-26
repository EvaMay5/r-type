# Networking

R-Type uses an authoritative server over UDP (standalone Asio).

- The **server** (`r-type_server`) runs the lobby and the whole game:
  movement, collisions, enemies, damage. It has no window and no sound.
- The **client** (`r-type_client`) finds a room, sends its keyboard state,
  and draws what the server says. The server always decides.

This page explains how the code implements the network: where it is, in which
order the systems run, how the lobby works and how lag is hidden. The exact
format of every packet is in the [protocol RFC](protocol.md).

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

## Where the code is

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

- Build every packet with `encode()` and read it with a `decode*()` function
  from `Protocol.cpp`. Never `memcpy` a struct onto the wire.
- When you change a packet, update `Protocol.*`, `ProtocolTests` and the
  [protocol RFC](protocol.md) in the same pull request, and bump `VERSION` if
  the wire format changes.
- The engine's network module stays protocol-agnostic: it moves bytes, the
  game gives them meaning.

## Tick order

The engine runs systems by stage, then in registration order inside a stage
(see [Architecture](architecture.md#the-main-loop)).

### Server

Headless: the network module only, fixed 60 Hz.

| Stage | System | Role |
|---|---|---|
| PreUpdate | `NetworkReceiveSystem` | Connections, disconnections, timeouts; lobby requests to `Lobby`; queues each client's inputs in its ship's `PlayerInput`. |
| PreUpdate | `PlayerControlSystem` | Applies one queued input per tick: `PlayerInput` → `Velocity`; fires a missile on a Shoot press. |
| Update | engine: `PositionSystem`, `CollisionSystem`, `LifeSystem` | Physics and damage. |
| PostUpdate | `EnemySpawnSystem` | During a game: spawns enemies, destroys those that left the screen. |
| PostUpdate | `SnapshotSystem` | Sends every `NetworkIdentity` + `Transform` to each in-game client, with the last input applied for it. |
| PostUpdate | `LobbySystem` | Drops members that left, ends the game when every ship is destroyed, sends room states every 500 ms. |

### Client

Every module.

| Stage | System | Role |
|---|---|---|
| PreUpdate | `InputSendSystem` | Sends `Connect` until welcomed, then (in game) the keys 60 times per second, and predicts the local ship with them. |
| PreUpdate | `NetworkReceiveSystem` | Welcome, lobby packets, snapshots: corrects the local ship, stores the positions of the other entities. |
| PreUpdate | `RemoteInterpolationSystem` | Spawns, moves and destroys the other entities on the render clock. |
| PreUpdate | `LobbySystem` | Repeats the lobby request of the current step every 500 ms; window title. |
| Update | `ShipAnimationSystem` | Ship tilt from its last vertical move. |
| Render | graphics: `InterpolationSystem`, `AnimationSystem`, `DrawSystem`... | Puts each `Transform` on its `Interpolation` target, animations, draw. |

The server order matters for prediction (see below): inputs are applied in
PreUpdate, ships move in Update, and snapshots are sent in PostUpdate.

## Lobby

Up to 16 clients can be connected; a room holds up to 4 players. The server
hosts **one room at a time** (`Lobby::MAX_HOSTED_ROOMS`, see
[Known limitations](architecture.md#known-limitations)).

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
messages, and every request is idempotent. The exact rules are in the
[protocol RFC](protocol.md#8-lobby-behavior).

## Hiding lag

Without help, the local ship would only move after a round trip to the
server, and the other entities would stutter whenever a snapshot arrives a
bit early or late.

### Prediction (local ship)

`InputSendSystem` sends one input per server tick and moves the ship right
away with `rtype::applyMove()` (`R-type/common/src/Movement.hpp`), the same
movement the server computes. Inputs are kept until a snapshot's `ackInput`
covers them. On each snapshot, `GameClient::reconcile()` takes the server
position and replays the inputs still pending. When client and server agree
(almost always), nothing visible happens.

Any change to how a ship moves goes in `applyMove()`, so that both sides keep
the same movement. Otherwise the client mispredicts and is corrected all the
time.

### Interpolation (other entities)

Entities are drawn `GameClient::INTERPOLATION_DELAY` (100 ms) in the past,
between the two snapshots around that time, so there is always a next
position to move towards. They also appear and disappear on that clock.

## Running

```sh
./build/R-type/r-type_server [port]          # default 4242
./build/R-type/r-type_client [host] [port]   # default 127.0.0.1 4242
```

Start the client from the root of the repository (for `assets/`). Each player
presses **Enter** when ready; **Escape** quits.

## Testing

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

## Security

The server trusts nothing from the client except its keys: every gameplay
decision is made on the server. Every received datagram goes through the
bounds-checked `ByteReader`, and malformed packets are dropped without
changing any state. The protocol has no authentication or encryption; see
[the protocol's security section](protocol.md#12-security-considerations).
