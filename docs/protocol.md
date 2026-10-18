# Network protocol (RENP v1)

This document specifies the binary protocol between an R-Engine server and its clients.
It is complete enough to write a new client: sections 1 to 8 are the engine protocol,
common to every game made with R-Engine; section 9 is what R-Type adds on top.

The key words MUST, MUST NOT, SHOULD and MAY are used as in RFC 2119.

## 1. Overview

- **Transport.** Everything, handshake included, goes over **one UDP socket** per peer.
  There is no TCP connection. The lobby-like traffic (connect, join notices) is small and
  rare, and a thin reliability layer on UDP (section 4) delivers it reliably. One socket
  means one parser and one hardening effort.
- **Authority.** The server simulates the game at a fixed tick rate (60 Hz for R-Type).
  Clients send only their **actions** (inputs). The server sends back the state of
  the entities. A client never sends positions, damage or scores, so a modified client
  cannot cheat on the game state.
- **Messages.** One datagram carries one header and one message. Message ids 0 to 31
  are the engine's (section 6). Ids 32 to 255 belong to the game (section 9).

Terms: *peer* is a client or the server. *Datagram* is one UDP packet. *Tick* is one
simulation step. *Reliable* means resent until acknowledged and delivered once, in order.

## 2. Encoding

Every field is written explicitly, in **network byte order (big-endian)**. Structs are
never copied as-is: padding, alignment and endianness differ between compilers and
platforms.

| Type | Size | Meaning |
|---|---|---|
| `u8`, `u16`, `u32`, `u64` | 1, 2, 4, 8 | unsigned integers, big-endian |
| `i16`, `i32` | 2, 4 | signed, two's complement, big-endian |
| `bool` | 1 | `0` or `1`; any other value makes the message malformed |
| `f32` | 4 | IEEE-754 bits, as a `u32` |
| `fx16(s)` | 2 | fixed point: `i16` holding `round(value × s)`, clamped to the `i16` range |
| `str(N)` | 1 + len | `u8` length then `len` bytes; `len ≤ N`; every byte in `0x20`–`0x7E` (printable ASCII) |
| `list(T, N)` | 2 + … | `u16` count (`≤ N`) then `count` elements of type `T` |

**Size limits.** A datagram is at most **1200 bytes** (header included), which stays under
every common path MTU, so IP fragmentation never happens. The header takes 19 bytes,
which leaves **1181 bytes** of payload.

**Strictness.** A message MUST use all its payload bytes: trailing bytes, a truncated
field, an out-of-range `bool`, a too-long string or a count larger than the remaining
bytes make it **malformed**. Unknown values of enum-like fields (reasons) MUST be kept and
treated as "unknown", not rejected.

## 3. Header

Every datagram starts with this 19-byte header:

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | `magic` | u16 | Always `0x5245` ("RE"). |
| 2 | `version` | u8 | `1` for this document. |
| 3 | `msg_id` | u8 | Message type (sections 6 and 9). |
| 4 | `flags` | u8 | Bit 0 `RELIABLE`, bit 1 `ACK_VALID`. Bits 2–7 MUST be 0. |
| 5 | `token` | u32 | Session token from CONNECT_ACCEPT; 0 during the handshake. |
| 9 | `seq` | u16 | Sender's packet sequence number, +1 for every datagram sent (wraps). |
| 11 | `ack` | u16 | Newest `seq` received from the peer. Meaningful only if `ACK_VALID`. |
| 13 | `ack_bits` | u32 | Bit *i* set means packet `ack − 1 − i` was received too. |
| 17 | `rel_seq` | u16 | Reliable ordering number if `RELIABLE`, else 0. |

```
 0               1               2               3
 0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7
+-------------------------------+---------------+---------------+
|          magic 0x5245         |    version    |    msg_id     |
+---------------+---------------+---------------+---------------+
|     flags     |                     token ...                 |
+---------------+---------------+---------------+---------------+
|  ... token    |              seq              |   ack ...     |
+---------------+---------------+---------------+---------------+
|  ... ack      |                  ack_bits ...                 |
+---------------+---------------+---------------+---------------+
| ... ack_bits  |            rel_seq            | payload ...
+---------------+-------------------------------+
```

There is no length field: the payload is the rest of the datagram. There is no
checksum: the UDP checksum already covers corruption, and every field is validated.

## 4. Reliability

UDP may lose, duplicate and reorder datagrams. Each message is sent either
**unreliable** (inputs, snapshots: a newer one replaces a lost one) or **reliable**
(spawns, destroys, game events: they must arrive once, in order).

**Acknowledgements (every datagram).**

- `seq` increases by one for every datagram sent, reliable or not.
- Every datagram carries `ack` and `ack_bits`, which acknowledge the last 33 datagrams
  received. Acks therefore ride on normal traffic for free. `ACK_VALID` is set once the
  sender has received at least one datagram.
- Sequence comparisons handle wrap-around: `a` is newer than `b` when
  `a ≠ b` and `(a − b) mod 65536 < 32768`.
- A datagram with a `seq` already received is a duplicate and is ignored.
- An unreliable datagram more than 32 behind the newest `seq` received is stale and is dropped.
- If a peer has to acknowledge something and has sent nothing for **33 ms**, it sends
  an ACK message (id 6, empty).

**Reliable messages (`RELIABLE` set).**

1. The sender gives each reliable message the next `rel_seq` (its own counter, starting at 1).
   At most 64 are in flight; the others wait in a queue of 1024.
2. If the datagram is not acknowledged after `max(50 ms, 1.5 × RTT)`, the message is sent
   again with a **new `seq` and the same `rel_seq`**.
3. The receiver delivers reliable messages strictly in `rel_seq` order. A message up to
   63 ahead of the expected one is buffered. A message already delivered is acknowledged
   again but not processed again.
4. A message 64 or more ahead is dropped and **not recorded as received**, so it is never
   acknowledged; the sender will resend it.
5. A reliable message that is still not acknowledged after **10 s** ends the connection.

**Keepalive and RTT.** Each peer sends PING every second; the other peer answers PONG with
the same fields. RTT = now − `time_ms`. The first sample is taken as-is, then smoothed:
`rtt = 7/8 × rtt + 1/8 × sample`.

**Timeout.** A peer that receives no valid datagram for **5 s** considers the connection
lost (reason `TIMEOUT`). This is how a crashed client is detected.

## 5. Connection lifecycle

```
Client                                        Server
  | CONNECT_REQUEST (game_id, nonce, name) ---->|  token 0
  |<---- CONNECT_ACCEPT (nonce, peer_id, rates) |  header token = new session token
  |      or CONNECT_REJECT (nonce, reason)      |  token 0
  | ... every datagram now carries the token ...|
  | INPUT every tick  ------------------------->|
  |<---------------- SPAWN / SNAPSHOT / DESTROY |
  | DISCONNECT (×3) --------------------------->|  or a 5 s timeout
```

1. The client picks a random 64-bit `nonce` and sends CONNECT_REQUEST every **250 ms**
   until it gets an answer, giving up after **5 s**.
2. The server answers:
   - CONNECT_REJECT `WRONG_GAME` if `game_id` is not its own,
   - CONNECT_REJECT `SERVER_FULL` if all slots are taken,
   - CONNECT_REJECT `VERSION_MISMATCH` if the header version differs,
   - otherwise CONNECT_ACCEPT. It creates a session with a random non-zero 32-bit `token`,
     sent in the **header** of the accept.
3. A CONNECT_REQUEST from an address that already has a session with the **same nonce**
   gets the same CONNECT_ACCEPT again (the first one was lost). With a **different nonce**,
   the old session is closed (the client restarted) and a new one is created.
4. A client MUST ignore an accept or a reject whose nonce is not its own.
5. **Session binding.** After the accept, a datagram is processed only if its source
   address **and** its `token` match a session. Anything else is silently dropped.
6. **Leaving.** A peer that leaves sends DISCONNECT three times (it is unreliable), then
   forgets the session. When the server closes a session (kick, shutdown) it does the same.

## 6. Engine messages

| Id | Name | Direction | Reliable | Payload |
|---|---|---|---|---|
| 0 | CONNECT_REQUEST | C → S | no | `game_id u32`, `nonce u64`, `name str(16)` |
| 1 | CONNECT_ACCEPT | S → C | no | `nonce u64`, `peer_id u16`, `tick_rate u8`, `snapshot_rate u8` |
| 2 | CONNECT_REJECT | S → C | no | `nonce u64`, `reason u8` |
| 3 | DISCONNECT | both | no (×3) | `reason u8` |
| 4 | PING | both | no | `ping_id u32`, `time_ms u32` (sender's clock) |
| 5 | PONG | both | no | the PING fields, echoed |
| 6 | ACK | both | no | empty |
| 7 | INPUT | C → S | no | `list(InputFrame, 8)`, newest first |
| 8 | SPAWN | S → C | yes | `list(SpawnEntry, 65535)` |
| 9 | DESTROY | S → C | yes | `list(net_id u32, 65535)` |
| 10 | SNAPSHOT | S → C | no | see below |
| 11–31 | reserved | | | MUST NOT be sent |

**Reasons** (`u8`): 0 quit, 1 timeout, 2 server full, 3 wrong game, 4 version mismatch,
5 invalid name, 6 kicked, 7 too many malformed packets, 8 flooding, 9 server shutdown,
10 cannot reach the server (client side only), 11 too many pending reliable messages.

### 6.1 Inputs

`InputFrame = seq u32, actions u32`. The client sends one INPUT per tick with its last
**8 frames**, newest first, so a lost datagram loses no input. `seq` increases by one per
tick. `actions` is a bit field: bits 0–3 are Up, Down, Left, Right for every game; bits 8
and up are the game's own (section 9).

The server keeps frames newer than the last one it queued, applies **one frame per tick**
to the entity owned by that client, keeps the last actions held when no new frame has
arrived, and skips old frames if more than 3 are waiting (the client catches up).

### 6.2 Entities

The server gives each replicated entity a `net_id u32` that is never reused during
the server's lifetime. An entity's components are encoded as:

```
components = count u8, then count × { component_id u8, length u8, data[length] }
```

The length lets a receiver skip a `component_id` it does not know. The meaning of ids
and data is the game's (section 9).

- `SpawnEntry = net_id u32, archetype u16, owner u16, components`. `archetype` tells the
  client what to display. `owner` is the `peer_id` that controls the entity, or 0.
  A client that connects late first receives a SPAWN with every existing entity.
- DESTROY lists entities that no longer exist.
- SNAPSHOT payload:

| Field | Type | Meaning |
|---|---|---|
| `tick` | u32 | server tick of this state |
| `last_input` | u32 | last INPUT `seq` of **this client** the server applied |
| `part` | u8 | index of this part (0-based) |
| `part_count` | u8 | number of parts for this tick (≥ 1) |
| `entries` | `list(SnapshotEntry, 65535)` | `SnapshotEntry = net_id u32, components` |

A snapshot is split into parts that each fit one datagram. The server sends one every
`tick_rate / snapshot_rate` ticks (every 2 ticks for R-Type). A client MUST ignore a
snapshot whose `tick` is older than the newest one it applied, and entries whose `net_id`
it does not know (its SPAWN has not arrived yet, or the entity is destroyed).

Clients SHOULD display entities about 100 ms in the past, interpolating between the
two snapshots around that time. This hides lost snapshots and network jitter.

## 7. Validation pipeline (server)

Every datagram goes through these steps in order. The first failure stops processing.

1. Size between 19 and 1200 bytes, `magic`, `version` (a CONNECT_REQUEST with a wrong
   version gets a CONNECT_REJECT), `flags` with no unknown bit.
2. CONNECT_REQUEST: `token` must be 0 and the payload valid, else silently dropped.
3. Source address and `token` must match a session, else silently dropped.
4. Flood limit: more than **300 datagrams in one second** from a session → kicked (`FLOODING`).
5. `msg_id` must be allowed from a client (DISCONNECT, PING, PONG, ACK, INPUT, or a game
   message the server registered).
6. The reliability layer (section 4) may drop it (duplicate, stale, too far ahead).
7. The payload is decoded strictly (section 2).

Steps 1, 5 and 7 count as **malformed**: more than **30 malformed datagrams in 10 s**
from a session → kicked (`MALFORMED`). Datagrams from unknown addresses are never
answered, except a CONNECT_REQUEST.

**Memory bounds.** The receive queue holds at most 4096 datagrams (more are dropped). Each
session keeps at most 64 reliable messages in flight, 1024 waiting, 64 buffered out of
order and 64 queued inputs. Decoding checks every count against the bytes left before
allocating anything. A malformed datagram therefore cannot crash the server or make it
allocate much.

## 8. Security notes

| Threat | Mitigation |
|---|---|
| Malformed or oversized datagrams | Strict decoding, bounded buffers (section 7), fuzz tests |
| Spoofed packets inside a session | Address + random 32-bit token must both match |
| A client sending state it does not own | Clients only send actions; the server simulates everything |
| Flooding by a connected client | 300 datagrams/s limit, then kick |
| Amplification (using the server to flood a third party) | Answers to unknown addresses (accept, reject) are smaller than the request |
| Joining the wrong server | `game_id` checked at connect time |

Known limits of v1, kept for a later version: traffic is **not encrypted or
authenticated** (anyone on the path can read it), and spoofed CONNECT_REQUESTs can take
free slots until they time out (5 s). A stateless cookie handshake (the server answers a
challenge and allocates nothing until the client echoes it) would remove the latter.

## 9. R-Type application layer

**`game_id`:** `0x52545950` ("RTYP"). Default port: **4242**. Up to **4 players**.
Tick rate 60, snapshot rate 30. The world is 800 × 450 units, origin top-left,
x to the right, y down.

**Action bits:** 0 Up, 1 Down, 2 Left, 3 Right, 8 Fire.

**Replicated components:**

| Id | Component | Data |
|---|---|---|
| 0 | Transform | `x fx16(4)`, `y fx16(4)`, `rotation_deg fx16(64)`, `scale_x fx16(1024)`, `scale_y fx16(1024)` |
| 1 | Velocity | `x fx16(64)`, `y fx16(64)` (units per tick) |
| 2 | Life | `current i32`, `max i32` |
| 3 | PlayerSlot | `slot u8` (0–3: the ship color) |

**Archetypes:** 1 player ship, 2 player missile, 3 enemy (Bydo), 4 enemy missile.

**Game messages:**

| Id | Name | Direction | Reliable | Payload |
|---|---|---|---|---|
| 32 | PLAYER_JOINED | S → C | yes | `peer_id u16`, `slot u8`, `name str(16)` |
| 33 | PLAYER_LEFT | S → C | yes | `peer_id u16`, `name str(16)`, `reason u8` (a disconnect reason: 1 means it crashed or lost its network) |

## 10. Example

A CONNECT_REQUEST from "Bob" to an R-Type server, with nonce `0x0102030405060708`
(35 bytes):

```
52 45        magic "RE"
01           version 1
00           msg_id CONNECT_REQUEST
00           flags
00 00 00 00  token 0 (handshake)
00 00        seq
00 00        ack
00 00 00 00  ack_bits
00 00        rel_seq
52 54 59 50  game_id "RTYP"
01 02 03 04 05 06 07 08   nonce
03 42 6F 62  name: length 3, "Bob"
```
