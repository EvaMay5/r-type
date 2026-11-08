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
        S->>C: Snapshot(tick, ackInput, [netId, type, x, y]...)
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
| `R-type/server/src/` | `GameServer` (clients), `Lobby` (rooms), `World` (one game per room: spawning, effects, scripts) and the server systems. |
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
| PostUpdate | `EffectSystem` | Destroys expired `Lifetime` entities (explosions) and spawns the scheduled explosions. |
| PostUpdate | `PowerUpSystem` | Randomly drops a power-up where enemies were killed and applies the ones touched by a ship. |
| PostUpdate | `SnapshotSystem` | Sends every `NetworkIdentity` + `Transform` (+ `NetState` byte and `Life` percentage) to each in-game client, with the last input applied for it. |
| PostUpdate | `LobbySystem` | Drops members that left, ends the game when every ship is destroyed, sends room states every 500 ms. |

**Client** (every module):

| Stage | System | Role |
|---|---|---|
| PreUpdate | `InputSendSystem` | Sends `Connect` until welcomed, then (in game) the keys 60 times per second, and predicts the local ship with them. |
| PreUpdate | `NetworkReceiveSystem` | Welcome, lobby packets, snapshots: corrects the local ship, stores the positions of the other entities. |
| PreUpdate | `RemoteInterpolationSystem` | Spawns, moves and destroys the other entities on the render clock. |
| PreUpdate | `LobbySystem` | Repeats the lobby request of the current step every 500 ms; window title. |
| Update | `ShipAnimationSystem` | Ship tilt from its last vertical move. |
| Update | `BossAnimationSystem` | Bio boss chest clip from the replicated `state`, blinks while it is hit. |
| Update | `HitFlashSystem` | Blinks enemies and the boss for 160 ms when their replicated `health` drops. |
| Render | graphics: `InterpolationSystem`, `AnimationSystem`, `DrawSystem`... | Puts each `Transform` on its `Interpolation` target, animations, draw. |

## Packets

The wire format (header, every packet, data types, error handling) is specified in the
[Protocol specification](protocol.md). In the code:

- Every value is written field by field in little-endian with the `Serializer` (never a
  `memcpy` of a struct), so padding and the host's endianness never change the bytes on
  the wire.
- `R-type/common/src/Protocol.*` has one `encode()` and one `decode*()` per packet type.
  A `decode*()` returns `std::nullopt` for every case of the spec's *Malformed packets*
  section, and callers simply skip the packet.
- If you add or change a packet, bump `VERSION` in `Protocol.hpp` and update
  [protocol.md](protocol.md) in the same pull request.

## Lobby

Up to 16 clients can be connected; a room holds up to 4 players, and the server hosts up
to 8 rooms (`Lobby::MAX_HOSTED_ROOMS`) that all play **at the same time**. Each room owns a
`World`: a separate `rengine::Engine` with its own registry, `SceneManager`,
`ScriptManager` (one Lua state per room), `PlayerControlSystem` and `SnapshotSystem`. The
main engine only runs the network and the lobby; its `LobbySystem` steps every room's
world once per tick (`Engine::step()`).

1. With no room, the client shows the main menu (client scene `menu`): the room list,
   refreshed every 500 ms, plus a "Create a room" entry. **Up/Down** choose,
   **Enter** joins or creates, **Esc** quits.
2. In the room, **Enter** toggles ready. The owner chooses the starting level with
   **Left/Right** (`SelectLevel`); every member sees it as "level N", carried by
   `RoomState`. When every member is ready, the server spawns one ship per slot, starts the
   chosen level and the room goes `InGame`; each member's `shipNetId` tells the client
   which ship is its own.
3. When every ship is destroyed, the room goes back to `Waiting` with nobody ready, and
   the world is cleared.

**Esc** in a room (waiting or in game) sends `RoomLeave` and goes back to the main menu.
The owner is the lowest remaining `clientId` when the owner leaves. A member leaving
mid-game loses its ship; the game goes on for the others. An empty room is deleted with
its world.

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
| Server never answers | After 5 s without a `Welcome`, the client shows "no answer from <address>" and prints in the console what to check: the address, the server's firewall, and that both builds use the same protocol version. |
| Packets from a stranger | The client drops every datagram whose source is not the server's endpoint, so nobody else can inject a `Snapshot`, `RoomState` or `ServerFull`. |
| Socket errors | `NetworkManager` logs send errors, receive errors, oversized sends (more than 1400 bytes) and a full incoming queue, at most once per second per kind with a count of the hidden repeats. "Port unreachable" (`connection_reset` / `connection_refused`, reported by Windows when the server is down) is ignored: the `Connect` retries and the timeout already cover it. |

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
