# Networking

R-Type uses an **authoritative server** over **UDP** (standalone Asio).

- The **server** (`r-type_server`) runs the lobby and the whole game: movement,
  collisions, enemies, damage. It has no window and no sound. It receives raw inputs and
  sends the state of the world to every player, every tick.
- The **client** (`r-type_client`) finds a room, sends its keyboard state and draws what
  the server says. The server always decides; the client only moves its own ship ahead
  of time (prediction) and corrects it from the snapshots (see [Lag](#lag)).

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
        S->>C: Snapshot(tick, ackInput, [netId, type, x, y, state, health]...)
    end
    Note over S: every ship destroyed: scene gameover,<br/>then scene lobby: RoomState phase = Waiting
    C->>S: Disconnect (on quit, best effort)
```

## Code layout

| Where | What |
|---|---|
| `R-engine/modules/network/src/NetworkManager` | UDP socket: `host()`, `connect()`, `send()`, `sendTo()`, `pollPacket()`. |
| `R-engine/modules/network/src/Serializer.hpp` | `ByteWriter` / `ByteReader`: little-endian read/write of integers and floats. |
| `R-engine/core/src/components/NetworkIdentity.hpp` | `netId` + `type` of a replicated entity. Same `netId` on the server and every client. |
| `R-engine/modules/graphics/src/components/Interpolation.hpp` + `systems/InterpolationSystem.hpp` | Moves a `Transform` towards the last received position. |
| `R-type/common/src/Protocol.*` | The R-Type packets: ids, constants, `encode()` / `decode*()`. |
| `R-type/common/src/Movement.hpp` | `applyMove()`: ship movement, shared by the server and the client's prediction. |
| `R-type/server/src/` | `GameServer` (clients, spawning), `Lobby` (rooms) and the server systems. |
| `R-type/client/src/` | `GameClient` (connection, room, netId → entity, assets) and the client systems. |

## Tick order

The engine runs systems by **stage** (`rengine::SystemStage`), then in registration
order inside a stage: `PreUpdate` → `Update` → `PostUpdate` every tick, `Render` once per
frame. The engine's own systems are in `Update`; the graphics module's in `Render`.

**Server** (headless: the network module only, fixed 60 Hz):

| Stage | System | Role |
|---|---|---|
| PreUpdate | `NetworkReceiveSystem` | Connections, disconnections, timeouts; lobby requests to `Lobby`; queues each client's inputs in its ship's `PlayerInput`. |
| PreUpdate | `PlayerControlSystem` | Applies one queued input per tick: `PlayerInput` → `Velocity`; fires a missile on a Shoot press. |
| Update | engine: `PositionSystem`, `CollisionSystem`, `LifeSystem` | Physics and damage. |
| PostUpdate | `EnemySpawnSystem` | During a game: spawns enemies, destroys those that left the screen. |
| PostUpdate | `SnapshotSystem` | Sends every `NetworkIdentity` + `Transform` to each in-game client, with the last input applied for it. |
| PostUpdate | `LobbySystem` | Drops members that left, ends the game when every ship is destroyed, sends room states every 500 ms. |

**Client** (every module):

| Stage | System | Role |
|---|---|---|
| PreUpdate | `InputSendSystem` | Sends `Connect` until welcomed, then (in game) the keys 60 times per second, and predicts the local ship with them. |
| PreUpdate | `NetworkReceiveSystem` | Welcome, lobby packets, snapshots: corrects the local ship, stores the positions of the other entities. |
| PreUpdate | `RemoteInterpolationSystem` | Spawns, moves and destroys the other entities on the render clock. |
| PreUpdate | `LobbySystem` | Repeats the lobby request of the current step every 500 ms; window title. |
| Update | `ShipAnimationSystem` | Ship tilt from its last vertical move. |
| Render | graphics: `InterpolationSystem`, `AnimationSystem`, `DrawSystem`... | Puts each `Transform` on its `Interpolation` target, animations, draw. |

## Packets

Every value is written **byte by byte in little-endian** with the `Serializer` (never a
`memcpy` of a struct), so padding and the host's endianness never change the bytes on the
wire. `float` is sent as its IEEE-754 bits in a `u32`.

Every packet starts with a 4-byte header:

| Offset | Type | Value |
|---|---|---|
| 0 | `u16` | magic `0x5254` ("RT") |
| 2 | `u8` | protocol version (`4`) |
| 3 | `u8` | packet type |

A packet with a wrong magic, version or type, or one that is too short, is ignored. A
count is checked against the bytes left before anything is read.

| Type | Id | Direction | Body |
|---|---|---|---|
| `Connect` | 1 | C → S | none |
| `Welcome` | 2 | S → C | `u32 clientId` |
| `Input` | 3 | C → S | `u32 sequence`, `u8 keys` (bits: Up 0, Down 1, Left 2, Right 3, Shoot 4) |
| `Snapshot` | 4 | S → C | `u32 tick`, `u32 ackInput` (last `Input.sequence` applied for this client), `u16 count`, then `count` × (`u32 netId`, `u8 type`, `f32 x`, `f32 y`, `u8 state`, `u8 health`) |
| `Disconnect` | 5 | C → S | none |
| `ServerFull` | 6 | S → C | none |
| `RoomListRequest` | 7 | C → S | none |
| `RoomList` | 8 | S → C | `u8 count`, then `count` × (`u16 roomId`, `u8 players`, `u8 maxPlayers`, `u8 phase`) |
| `RoomCreate` | 9 | C → S | `u8 maxPlayers` (1 to 4) |
| `RoomJoin` | 10 | C → S | `u16 roomId` |
| `RoomLeave` | 11 | C → S | none |
| `Ready` | 12 | C → S | `u8 ready` (0 or 1) |
| `RoomState` | 13 | S → C | `u16 roomId`, `u32 ownerClientId`, `u8 maxPlayers`, `u8 phase`, `u8 count`, then `count` × (`u32 clientId`, `u8 slot`, `u8 ready`, `u32 shipNetId`), then `u8 length` + `length` bytes: the server's current [scene](scenes.md) name |
| `RoomError` | 14 | S → C | `u8 code`: 1 room not found, 2 room full, 3 game in progress, 4 too many rooms, 5 invalid parameters |

Room phase: `0` waiting, `1` in game. Entity types (`NetworkIdentity::type`): `1` Player,
`2` Enemy, `3` PlayerMissile, `4` EnemyMissile, `5` Boss, `6` BossFireball, `7` BossOrb,
`8` BossSpinner, `9` Explosion, `10` BigExplosion.

`state` is the entity's `NetState` component (0 without one). For a Boss, its low 4 bits
are the animation (`0` closed, `1` opening, `2` open, `3` closing) and bit 7 is set while
it is hurt. `health` is the remaining `Life` in percent (0 without a `Life`); the client
draws it as the boss health bar.

A snapshot is limited to one 1400-byte datagram, so at most `MAX_SNAPSHOT_ENTITIES` (106)
entities. The server logs a warning if the world is bigger; past that, clients would
despawn the entities that did not fit.

## Lobby

Up to 16 clients can be connected; a room holds up to 4 players. The engine has a single
registry, so the server hosts **one room at a time** (`Lobby::MAX_HOSTED_ROOMS`).

1. With no room, the client asks for the list. It joins the first waiting room that has a
   free slot, or creates one if there is none.
2. In the room, **Enter** toggles ready. When every member is ready, the server spawns one
   ship per slot and the room goes `InGame`; each member's `shipNetId` tells the client
   which ship is its own.
3. When every ship is destroyed, the room goes back to `Waiting` with nobody ready, and
   the world is cleared.

The owner is the lowest remaining `clientId` when the owner leaves. A member leaving
mid-game loses its ship; the game goes on for the others.

**No reliability layer.** Lobby packets can be lost like any other, so both sides
*repeat state* instead of resending messages: the client repeats the request of its
current step every 500 ms, the server answers with the current `RoomState`, and sends it
to the room every 500 ms anyway. Every request is idempotent: a repeated `RoomCreate` or
`RoomJoin` from a member just gets the room state again, and `Ready` sets a value. These
repeats also keep the client from timing out while it waits.

## Dealing with UDP

| Problem | What we do |
|---|---|
| Lost packets | Nothing is resent: the next `Input` (every tick), `Snapshot` (every tick) or room packet (every 500 ms) replaces it. `Connect` is repeated every 500 ms until answered; a repeated `Connect` gets the same `Welcome`. |
| Reordered packets | `Input.sequence` and `Snapshot.tick` only go up: anything older than the last applied one is dropped (comparison is wrap-safe). |
| Late or bunched inputs | The server queues them (`PlayerInput::queue`, at most 4) and applies one per tick, like the client predicted them. With nothing queued, the previous keys are kept. |
| Silent peer | The server drops a client after 5 s without packets (its ship is destroyed, it leaves its room). The client goes back to "connecting" after 5 s without packets. |

## Lag

Without help, the local ship would only move after a round trip to the server, and the
other entities would stutter whenever a snapshot arrives a bit early or late.

- **Prediction (local ship).** `InputSendSystem` sends one input per server tick and moves
  the ship right away with `rtype::applyMove()` (`R-type/common/src/Movement.hpp`), the
  same movement the server computes. Inputs are kept until a snapshot's `ackInput` covers
  them; on each snapshot, `GameClient::reconcile()` takes the server position and replays
  the inputs still pending. When client and server agree (almost always), nothing
  visible happens.
- **Interpolation (everything else).** Entities are drawn
  `GameClient::INTERPOLATION_DELAY` (100 ms) in the past, between the two snapshots around
  that time, so there is always a next position to move towards. They also appear and
  disappear on that clock.

Prediction needs a snapshot's position to include exactly the inputs up to its
`ackInput`: inputs are applied in PreUpdate, ships move in Update, snapshots are sent in
PostUpdate. `IntegrationTests` checks it. Anything that changes how a ship moves must be
changed in `applyMove()` too, or the client will mispredict and be corrected all the time.

## Run

```sh
./build/R-type/r-type_server [port]          # default 4242
./build/R-type/r-type_client [host] [port]   # default 127.0.0.1 4242
```

Start the client from the root of the repository (for `assets/`). Each player presses
**Enter** when ready; **Escape** quits.

## Testing

```sh
cd build && ctest --output-on-failure
```

| Test | What it covers |
|---|---|
| `ProtocolTests` | the `Serializer`, header checks, every packet round-trip, every truncation, forged counts |
| `IntegrationTests` | a real server and two scripted clients on loopback: connect, room create / join, ready, game, inputs, snapshots matching `ackInput` (prediction), missiles, enemies, game over, a player leaving |

To try a bad network on Linux: `sudo tc qdisc add dev lo root netem loss 5% delay 50ms reorder 10%`
(and `sudo tc qdisc del dev lo root` afterwards).
