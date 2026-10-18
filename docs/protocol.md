# Network protocol

R-Type uses a binary protocol over **UDP**. Code: `R-type/common/src/Protocol.hpp`
(messages) and `R-engine/src/network/Serializer.hpp` (byte order).

## Principles

- **The server is authoritative.** Clients only send their inputs. The server runs the
  whole game (movement, shots, collisions, enemies) and tells the clients what exists.
- **Snapshots, not events.** Every tick the server sends the state of *every* entity.
  A client creates the entities it does not know yet, updates the others, and deletes
  the ones that are no longer listed.
- **Nothing is resent.** A lost snapshot is replaced by the next one a tick later. A lost
  input is replaced by the next one too: shots are sent as a counter, so a shot is never
  lost, only delayed.
- **Clients interpolate, they never guess.** See [Client rendering](#client-rendering).

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server

    loop every 0.5 s until answered
        C->>S: HELLO
    end
    S->>C: WELCOME (playerId)
    loop every frame
        C->>S: INPUT (seq, buttons, shots)
        S->>C: SNAPSHOT (tick, entities...)
    end
    C->>S: BYE
```

## Encoding

- All integers are **big-endian** (network byte order).
- Floats are IEEE 754 single precision, sent as their 32-bit pattern, big-endian.
- One message per datagram. A datagram is at most **1400 bytes** (`MAX_PACKET_SIZE`).

### Header (4 bytes, every message)

| Offset | Type | Field | Value |
|---|---|---|---|
| 0 | u16 | magic | `0x5254` ("RT"). Datagrams with another value are ignored. |
| 2 | u8 | version | `2`. See [Versioning](#versioning). |
| 3 | u8 | type | One of the message types below. |

## Client → Server

### `0x01` HELLO

No payload. Asks to join. The client repeats it every **0.5 s** until it gets a WELCOME
or a REJECT. The server answers every HELLO, so a lost WELCOME is fixed by the next HELLO.

### `0x02` INPUT

Sent every frame once joined. Also works as the client's keep-alive.

| Type | Field | Meaning |
|---|---|---|
| u32 | seq | Starts at 1, +1 per INPUT. The server drops an INPUT whose `seq` is not greater than the last one it applied (UDP can reorder datagrams). |
| u8 | buttons | Bits held down: `0x01` up, `0x02` down, `0x04` left, `0x08` right. |
| u8 | shots | Shots fired since joining, wraps at 256. The server fires `shots - previous shots` missiles (at most 5 per INPUT). |

### `0x03` BYE

No payload. The client leaves. Without it the server drops the client after **3 s**
without any datagram from it.

## Server → Client

### `0x10` WELCOME

| Type | Field | Meaning |
|---|---|---|
| u8 | playerId | `1` to `4`. Also the ship colour. |

### `0x11` REJECT

| Type | Field | Meaning |
|---|---|---|
| u8 | reason | `1` server full (4 players), `2` version mismatch. |

### `0x12` SNAPSHOT

Sent every tick to every client.

| Type | Field | Meaning |
|---|---|---|
| u32 | tick | Increases every server tick. |
| u32 | time | Milliseconds since the server started, when this snapshot was made. |
| u8 | part | Index of this part, `0` to `partCount - 1`. |
| u8 | partCount | Number of parts for this tick, at least 1. |
| u8 | count | Number of entities in this part. |
| *count* × 22 bytes | entities | See below. |

Entity (22 bytes):

| Type | Field | Meaning |
|---|---|---|
| u32 | netId | Unique for the whole game, never reused (unlike entity indices). |
| u8 | kind | `1` player ship, `2` missile, `3` enemy. Unknown kinds are ignored. |
| u8 | owner | `playerId` for a ship or its missiles, `0` otherwise. |
| f32 | x | Position, pixels. |
| f32 | y | |
| f32 | vx | Velocity, pixels per server tick. The client uses `vy` for the ship tilt animation. |
| f32 | vy | |

A part holds at most 62 entities (`(1400 - 4 - 11) / 22`). Bigger worlds are split into
several parts with the same `tick`. The client:

- ignores parts of a tick older than the one it is receiving;
- creates and updates entities from every part as it arrives;
- adds a position sample to every entity listed, from every part as it arrives;
- marks the entities it did not see as gone at that snapshot's `time`, **only once all
  parts of a tick have arrived**. If a part is lost, nothing is marked for that tick; the
  next complete tick does it.

## Client rendering

The client draws the world **50 ms in the past** (`INTERPOLATION_DELAY_MS`), between two
snapshots it already has:

- It keeps the offset between its clock and the server `time`. The smallest offset seen
  comes from the fastest datagram and is taken at once; bigger ones are followed slowly,
  so network jitter does not shake the picture.
- Render time = server time now − 50 ms. Each entity is placed on the line between the
  last sample before the render time and the first one after it.
- If no later sample has arrived yet (lost or late snapshots), the entity waits at its
  last known position. It is never moved ahead of the server, so it never has to be
  moved back: there are no rollbacks.
- An entity appears when the render time reaches its first sample, and disappears when
  it reaches the time it was marked as gone.

50 ms is 3 server ticks: up to 2 snapshots in a row can be lost without any visible
stop. The cost is that what you see, your own ship included, is 50 ms behind the server.

## Server timeline

The server runs at a fixed **60 ticks per second**, without vsync: with vsync the tick
would follow the monitor, and the compositor slows a hidden window down to 1 frame per
second. Each tick, the server:

1. reads every datagram received (HELLO, INPUT, BYE);
2. drops clients silent for 3 s;
3. sets each ship's velocity from its last buttons;
4. spawns an enemy wave every 4 s while someone is playing;
5. runs the engine systems (position, collisions, life);
6. sends the snapshot.

## Versioning

Any change to the layout of a message must increase `VERSION`. The server answers a
HELLO of another version with REJECT `2`. A client accepts a REJECT whatever its
version, so it can tell the player why it cannot join.
