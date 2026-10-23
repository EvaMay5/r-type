# Networking

The protocol itself is specified in
[`R-Type-Network-Protocol-RTNP.md`](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2/blob/main/R-Type-Network-Protocol-RTNP.md)
(RTNP v1). This page maps it to the code.

## Where things are

| Spec section | Code |
|---|---|
| 2. Encoding (`u8`…`u64`, `str`, `pos`, `vel`) | `R-protocol/src/Codec.hpp`, `FixedPoint.hpp` |
| 3. Header | `R-protocol/src/Header.hpp` |
| 4. Reliability (seq, acks, resends, ordering) | `R-protocol/src/Connection.hpp` |
| 5. Handshake cookie | `R-protocol/src/SipHash.hpp`, `R-type/server/src/network/HandshakeGuard.hpp` |
| 5. Client handshake | `R-type/client/src/network/ServerConnection.hpp` |
| 6. Opcodes, directions, states, sizes | `R-protocol/src/OpcodeTable.cpp` (one table) |
| 7. Messages | `R-protocol/src/Messages.hpp` (one struct per message) |
| 7.2 Rooms | `R-type/server/src/lobby/Lobby.hpp` |
| 7.3 Game, snapshots | `R-type/server/src/game/Game.hpp`, `R-type/server/src/systems/SnapshotSystem.hpp`, `R-type/client/src/world/WorldMirror.hpp` |
| 8. Validation pipeline, limits | `R-protocol/src/Packet.hpp` (steps 1-4), `R-type/server/src/network/Server.cpp` |

`r-protocol` uses only the standard library and is linked by both sides, so the two can
never disagree on the format.

## Sending and receiving

```cpp
// Encode: one struct per message, the opcode comes from the type.
server.send(rtnp::RoomJoin{.roomId = 3});

// Decode: validated header, then payload.
rtnp::RawPacket raw;
if (rtnp::readPacket(datagram, rtnp::Direction::ToServer, raw) == rtnp::PacketError::None)
    if (auto message = rtnp::decode(raw.info->opcode, raw.payload))
        std::visit(/* ... */, *message);
```

`decode` never reads outside the buffer and checks every count against its maximum and
against the bytes left **before** looping, so a forged `count = 255` cannot allocate or
overread. Unknown error codes, event codes and entity types are kept as values and ignored
by the client, never rejected.

## The reliability layer

`rtnp::Connection` is one established session. It owns no socket and reads no clock:

```cpp
connection.receive(header, message, now);   // after validation; false = dropped, not acked
while (auto m = connection.poll()) { ... }  // reliable ones in order, exactly once
connection.send(message, now);              // reliable opcodes go through the window
connection.update(now);                     // resends, standalone ACK, PING, every tick
for (auto &datagram : connection.takeOutgoing()) socket.send(datagram);
```

This makes it testable without a network: `tests/ConnectionTests.cpp` runs two
connections over a simulated link with 30 % loss, duplicates and reordering.

PING / PONG and ACK are handled inside `Connection`. RTT comes from PONG.

## Decisions that refine the spec

These are also written in the RTNP document:

- **Reliable messages are state-checked at delivery.** A well-formed reliable message that
  no longer applies in the current state is acknowledged and ignored. Otherwise it would
  block the reliable stream until timeout (e.g. ROOM_STATE in flight when the client sends
  ROOM_LEAVE).
- **ROOM_STATE is accepted in LOBBY**: it is the answer to ROOM_CREATE / ROOM_JOIN.
- **A wrong state is not "malformed"**: inputs in flight around GAME_START / GAME_OVER
  must not get a player kicked.
- **The client enters IN_GAME after sending GAME_LOADED**, and sends inputs once the first
  snapshot arrives.

## Lag

Without help, the local ship would only move a round trip after the key press, and the
other entities would stutter whenever a snapshot arrives a bit early or late.

- **Prediction (local ship).** `InputSendSystem` sends one input per tick and
  `ShipPrediction` moves the ship right away with `rtype::applyMove()`
  (`R-type/common/Movement.hpp`), the same movement the server computes. Inputs are kept
  until a snapshot's `last_input_seq` covers them; on each snapshot,
  `ShipPrediction::reconcile()` takes the server position and replays the inputs still
  pending. When client and server agree, nothing visible happens.
- **Interpolation (everything else).** `WorldMirror` draws the other entities
  `INTERPOLATION_DELAY` (100 ms) in the past, between the two snapshots around that time
  (`RemoteInterpolationSystem`). Past the newest snapshot they are extrapolated with its
  velocity for up to 250 ms, then frozen (section 7.3). They also appear and disappear on
  that clock.

Prediction needs a snapshot's position to include **exactly** the inputs up to its
`last_input_seq`: `PlayerControlSystem` applies inputs in PreUpdate, the physics moves the
ships in Update, and `SnapshotSystem` sends in PostUpdate. `IntegrationTests` checks it.

Anything that changes how a ship moves (speed, bounds) must go through `applyMove()`, or
the client will mispredict and be corrected all the time.

## Testing

```sh
cd build && ctest --output-on-failure
```

| Test | What it covers |
|---|---|
| `CodecTests` | reader bounds, string rules, wrap-around, fixed point, SipHash vectors |
| `MessageTests` | the byte-by-byte example of section 9.2, every message at max size, malformed payloads, fuzzing (200 000 random datagrams, every truncation) |
| `ConnectionTests` | ordering, loss, duplicates, receive window, ack bits, overflow, timeouts, RTT |
| `IntegrationTests` | a real server and two scripted clients on loopback: handshake, room, ready, game, inputs, snapshots match `last_input_seq` (prediction), destroys, a player leaving |

To try a bad network on Linux: `sudo tc qdisc add dev lo root netem loss 5% delay 50ms reorder 10%`
(and `sudo tc qdisc del dev lo root` afterwards).
