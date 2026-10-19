# Networking

R-Type uses an **authoritative server** over **UDP** (standalone Asio).

- The **server** (`r-type_server`) runs the whole game: movement, collisions, enemies,
  damage. It has no window and no sound. It receives raw inputs and sends the state of
  the world to every client, every tick.
- The **client** (`r-type_client`) only sends its keyboard state and draws what the
  server says. It never decides where anything is.

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server
    C->>S: Connect (every 500 ms until answered)
    S->>C: Welcome(shipNetId)   or ServerFull
    loop every client frame
        C->>S: Input(sequence, keys)
    end
    loop every server tick (60 Hz)
        S->>C: Snapshot(tick, [netId, type, x, y]...)
    end
    C->>S: Disconnect (on quit, best effort)
```

## Code layout

| Where | What |
|---|---|
| `R-engine/src/network/NetworkManager` | UDP socket: `host()`, `connect()`, `send()`, `sendTo()`, `pollPacket()`. |
| `R-engine/src/network/Serializer.hpp` | `ByteWriter` / `ByteReader`: little-endian read/write of integers and floats. |
| `R-engine/src/components/NetworkIdentity.hpp` | `netId` + `type` of a replicated entity. Same `netId` on the server and every client. |
| `R-engine/src/components/Interpolation.hpp` + `systems/InterpolationSystem.hpp` | Smoothly moves a `Transform` towards the last received position. |
| `R-type/common/src/Protocol.*` | The R-Type packets: ids, constants, `encode()` / `decode*()`. |
| `R-type/server/src/` | `GameServer` (clients, spawning) and the server systems. |
| `R-type/client/src/` | `GameClient` (connection, netId → entity, assets) and the client systems. |

## Tick order

The engine runs systems by **stage** (`rengine::SystemStage`), then in registration
order inside a stage: `PreUpdate` → `Update` → `PostUpdate` → `Render`. The engine's
own systems are in `Update`, except `DrawSystem` which is in `Render`.

**Server** (headless, fixed 60 Hz, `EngineConfig::headless = true`):

| Stage | System | Role |
|---|---|---|
| PreUpdate | `NetworkReceiveSystem` | Handshakes, disconnections, timeouts; stores each client's keys in its ship's `PlayerInput`. |
| PreUpdate | `PlayerControlSystem` | `PlayerInput` → `Velocity`; fires a missile on a Shoot press. |
| Update | engine: `PositionSystem`, `CollisionSystem`, `LifeSystem`, ... | Physics and damage. |
| PostUpdate | `EnemySpawnSystem` | Spawns enemies, destroys those that left the screen. |
| PostUpdate | `SnapshotSystem` | Sends every `NetworkIdentity` + `Transform` to every client. |

**Client** (window, vsync):

| Stage | System | Role |
|---|---|---|
| PreUpdate | `InputSendSystem` | Sends `Connect` until welcomed, then the keys every frame. |
| PreUpdate | `NetworkReceiveSystem` | Applies snapshots: spawn new netIds, retarget known ones, destroy missing ones. |
| Update | engine: `InterpolationSystem`, `AnimationSystem`, ... + `ShipAnimationSystem` | Smooth movement, animations. |
| Render | `DrawSystem` | Draw. |

## Packets

Every value is written **byte by byte in little-endian** (never a `memcpy` of a
struct), so padding and the host's endianness never change the bytes on the wire.
`float` is sent as its IEEE-754 bits in a `u32`.

Every packet starts with a 4-byte header:

| Offset | Type | Value |
|---|---|---|
| 0 | `u16` | magic `0x5254` ("RT") |
| 2 | `u8` | protocol version (`1`) |
| 3 | `u8` | packet type |

A packet with a wrong magic, version or type, or one that is too short, is ignored.

| Type | Id | Direction | Body |
|---|---|---|---|
| `Connect` | 1 | C → S | none |
| `Welcome` | 2 | S → C | `u32 shipNetId` |
| `Input` | 3 | C → S | `u32 sequence`, `u8 keys` (bits: Up 0, Down 1, Left 2, Right 3, Shoot 4) |
| `Snapshot` | 4 | S → C | `u32 tick`, `u16 count`, then `count` × (`u32 netId`, `u8 type`, `f32 x`, `f32 y`) |
| `Disconnect` | 5 | C → S | none |
| `ServerFull` | 6 | S → C | none |

Entity types (`NetworkIdentity::type`): `1` Player, `2` Enemy, `3` PlayerMissile.

A snapshot is limited to one 1400-byte datagram, so at most
`MAX_SNAPSHOT_ENTITIES` (106) entities. The server logs a warning if the world is
bigger; past that, clients would despawn the entities that did not fit.

## Dealing with UDP

| Problem | What we do |
|---|---|
| Lost packets | Nothing is resent: the next `Input` (every frame) or `Snapshot` (every tick) replaces it. `Connect` is repeated every 500 ms until answered; a repeated `Connect` gets a new `Welcome`. |
| Reordered packets | `Input.sequence` and `Snapshot.tick` only go up: anything older than the last applied one is dropped (comparison is wrap-safe). |
| A tap shorter than one tick | The server latches a Shoot press (`PlayerInput::shootPressed`) until the next tick fires it. |
| Silent peer | The server drops a client after 5 s without packets (and destroys its ship). The client goes back to "connecting" after 5 s without snapshots. |

## Run

```sh
./build/debug/R-type/r-type_server [port]          # default 4242
./build/debug/R-type/r-type_client [host] [port]   # default 127.0.0.1 4242
```

Up to 4 clients. Start the client from the root of the repository (for `assets/`).

## Add a replicated entity type

1. Add the id to `rtype::net::EntityType` (`R-type/common/src/Protocol.hpp`).
2. Server: add a `GameServer::spawnXxx()` that calls `spawnReplicated(type)` and adds
   the gameplay components. Destroy it with `GameServer::destroy()` (or a `DeathEvent`).
3. Client: add a `case` in `GameClient::spawn()` with its `Sprite` / `Animation`.

Nothing else: the snapshot already carries every entity with a `NetworkIdentity`.
