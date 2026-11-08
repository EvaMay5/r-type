# R-Type Network Protocol (RTNP) — Version 4

```text
R-Type Team                                                    Epitech PGE3 2026
Category: Informational                                            November 2026

                    R-Type Network Protocol (RTNP), Version 4
```

## Status of this Memo

This document specifies the binary protocol spoken between the R-Type server and its
clients. It is the reference for anyone who wants to write a compatible client or server,
in any language. It does not describe how our own implementation is organised; for that,
see [Networking](network.md).

## Abstract

RTNP is a datagram protocol carried over UDP. A single **authoritative server** runs the
game simulation and the lobby. **Clients** send the state of their controls and requests
for the lobby; the server sends back the state of the lobby and, during a game, a full
snapshot of the world on every simulation tick. RTNP has no reliability layer: every
piece of state that matters is sent again periodically, so a lost datagram is simply
replaced by the next one.

## Table of Contents

1. [Conventions and Terminology](#1-conventions-and-terminology)
2. [Transport](#2-transport)
3. [Data Types](#3-data-types)
4. [Packet Format](#4-packet-format)
5. [Packet Definitions](#5-packet-definitions)
6. [Protocol Operation](#6-protocol-operation)
7. [Error Handling](#7-error-handling)
8. [Security Considerations](#8-security-considerations)
9. [Constants](#9-constants)
10. [Examples](#10-examples)

---

## 1. Conventions and Terminology

The key words **MUST**, **MUST NOT**, **REQUIRED**, **SHALL**, **SHALL NOT**, **SHOULD**,
**SHOULD NOT**, **RECOMMENDED**, **MAY** and **OPTIONAL** in this document are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

| Term | Meaning |
|---|---|
| Server | The single process that owns the game state and the lobby. |
| Client | A process controlling one player. It is identified by its UDP endpoint (address + port). |
| Endpoint | An IP address and a UDP port. |
| Packet | The payload of exactly one UDP datagram. RTNP never splits a packet over several datagrams. |
| Octet | 8 bits. |
| Tick | One step of the server simulation. The server runs at a fixed rate of 60 ticks per second. |
| Room | A group of 1 to 4 clients that play one game together. |
| Entity | An object of the game world that the server replicates to clients (ship, enemy, missile). |
| `C → S` | Packet sent by a client to the server. |
| `S → C` | Packet sent by the server to a client. |

## 2. Transport

- RTNP runs over **UDP** (IPv4 or IPv6). The server listens on port **4242** by default;
  the port MAY be changed by configuration.
- Each UDP datagram carries **exactly one** RTNP packet.
- A packet MUST NOT be larger than **1400 octets**, so that it fits in one Ethernet frame
  without IP fragmentation. Receivers MUST accept datagrams of at least 1500 octets.
- The server identifies a client **only by its source endpoint**. A client MUST use the
  same local endpoint for the whole session.

## 3. Data Types

All multi-octet values are encoded in **little-endian** order (least significant octet
first). This differs from the "network byte order" (big-endian) used by most Internet
protocols, and implementations MUST NOT assume big-endian. Values are written field by
field with no padding and no alignment between them.

| Name | Size (octets) | Description |
|---|---|---|
| `u8` | 1 | Unsigned integer, 0 to 255. |
| `u16` | 2 | Unsigned integer, 0 to 65 535, little-endian. |
| `u32` | 4 | Unsigned integer, 0 to 4 294 967 295, little-endian. |
| `f32` | 4 | IEEE 754 binary32 floating-point number, sent as the `u32` holding its bit pattern (so also little-endian). |
| `bool` | 1 | A `u8`. Senders MUST send `0` (false) or `1` (true). Receivers MUST treat any non-zero value as true. |
| `bitfield8` | 1 | A `u8` in which each bit has its own meaning. Bit 0 is the least significant bit. Bits not defined by this document MUST be sent as 0 and MUST be ignored by receivers. |
| `string8` | 1 + N | A `u8` length N, followed by N octets of text. There is no terminating zero. Text SHOULD be printable US-ASCII. |
| `T[n]` | n × size(T) | A sequence of n elements of type T, one after the other. The count n is always sent in a preceding field. |

The following named values are carried by the integer types above:

| Name | Type | Values |
|---|---|---|
| Client ID | `u32` | Assigned by the server, unique while the client is connected. Starts at 1; 0 is never assigned. |
| Room ID | `u16` | Assigned by the server. Starts at 1; 0 is never assigned. |
| Net ID | `u32` | Identifies one entity of a room's game, the same on the server and every member of that room. Each room has its own net IDs, so two rooms can use the same value. Starts at 1; 0 means "no entity". |
| Room phase | `u8` | `0` Waiting (lobby), `1` InGame. Any other value is invalid. |
| Entity type | `u8` | `1` Player ship, `2` Enemy, `3` Player missile, `4` Enemy missile, `5` Boss, `6` Boss missile, `7` Bio boss, `8` Bio boss fireball, `9` Bio boss orb, `10` Bio boss spinner, `11` Explosion, `12` Big explosion, `13` Zigzag, `14` Seeker, `15` Walker, `16` Mine, `17` Hopper, `18` Gunship, `19` Rocket, `20` Plasma, `21` Warship, `22` Warship pod, `23` Charged missile, `24` Power-up. |
| Position | `f32` × 2 | World coordinates of the entity: x grows to the right, y grows downwards, origin at the top-left corner. The world is 800 × 450 units. |

## 4. Packet Format

Every packet starts with the same 4-octet header, followed by a body whose layout depends
on the packet type.

```text
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|          Magic (u16)          |  Version (u8) |   Type (u8)   |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                         Body (variable)                     ...
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Value |
|---|---|---|---|
| 0 | Magic | `u16` | `0x5254`. On the wire: octet `0x54` then octet `0x52`. |
| 2 | Version | `u8` | `7` for this document. |
| 3 | Type | `u8` | One of the packet types of [section 5](#5-packet-definitions) (1 to 15). |

### Packet types

| Type | Name | Direction | Total size (octets) |
|---|---|---|---|
| 1 | Connect | C → S | 4 |
| 2 | Welcome | S → C | 8 |
| 3 | Input | C → S | 9 |
| 4 | Snapshot | S → C | 18 + 15 × count |
| 5 | Disconnect | C → S | 4 |
| 6 | ServerFull | S → C | 4 |
| 7 | RoomListRequest | C → S | 4 |
| 8 | RoomList | S → C | 5 + 5 × count |
| 9 | RoomCreate | C → S | 5 |
| 10 | RoomJoin | C → S | 6 |
| 11 | RoomLeave | C → S | 4 |
| 12 | Ready | C → S | 5 |
| 13 | RoomState | S → C | 15 + 10 × count + length |
| 14 | RoomError | S → C | 5 |
| 15 | SelectLevel | C → S | 5 |

## 5. Packet Definitions

Offsets below are relative to the start of the body (that is, after the 4-octet header).

### 5.1. Connect (1) — C → S

Body: empty.

Asks the server to register the sender. The client MUST repeat it every **500 ms**
until it receives a `Welcome` or a `ServerFull`.

### 5.2. Welcome (2) — S → C

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | clientId | `u32` | Client ID given to this endpoint. |

Answer to `Connect`. If the endpoint is already registered, the server MUST answer with
the same client ID again, so repeating `Connect` is harmless.

### 5.3. Input (3) — C → S

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | sequence | `u32` | Increases by 1 for every Input sent. Wraps from 2³² − 1 to 0. |
| 4 | keys | `bitfield8` | Controls held during this tick. |

Bits of `keys`:

| Bit | Mask | Meaning |
|---|---|---|
| 0 | `0x01` | Up |
| 1 | `0x02` | Down |
| 2 | `0x04` | Left |
| 3 | `0x08` | Right |
| 4 | `0x10` | Shoot |
| 5–7 | — | Reserved, MUST be 0. |

During a game, the client SHOULD send one `Input` per tick (60 per second). Inputs carry
the *state* of the controls, not key presses: the server fires a missile when Shoot goes
from 0 to 1 between two applied inputs.

### 5.4. Snapshot (4) — S → C

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | tick | `u32` | Server tick at which the snapshot was taken. Increases by 1 per tick. |
| 4 | ackInput | `u32` | `sequence` of the last `Input` of *this* client that the server has applied, or 0 if none. |
| 8 | shipSpeed | `f32` | Speed of *this* client's ship in units per tick, used to predict its movement. |
| 12 | count | `u16` | Number of entities that follow. |
| 14 | entities | Entity[count] | See below. |

Each Entity is 15 octets:

```text
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                          netId (u32)                          |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   type (u8)   |                    x (f32) ...
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
      ... x      |                    y (f32) ...
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
      ... y      |  state (u8)   |  health (u8)  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | netId | `u32` | Net ID of the entity. |
| 4 | type | `u8` | Entity type. |
| 5 | x | `f32` | Horizontal position. |
| 9 | y | `f32` | Vertical position. |
| 13 | state | `u8` | Type-specific state, 0 when unused. For a Bio boss: bits 0–3 are the chest animation (`0` closed, `1` opening, `2` open, `3` closing) and bit 7 is set while it is being hit. For a Walker: `0`/`1` walking left/right, `2`/`3` aiming level left/right, `4`/`5` aiming diagonally up left/right, `6`/`7` aiming up left/right. For a Hopper: `0`/`1`/`2` standing/crouching/jumping facing left, `3`/`4`/`5` the same facing right. For a Mine: `0` closed, `1` armed. For a Rocket: its heading, `0` to `15` in steps of 22.5° clockwise from +x (`0` right, `4` down, `8` left, `12` up). For a Power-up: `0` extra shot, `1` damage, `2` speed. |
| 14 | health | `u8` | Remaining life in percent (0 to 100, rounded up), 0 for entities without life. |

A snapshot describes the **whole** replicated world of the receiver's room: an entity that
was in the previous snapshot and is missing from this one has been destroyed. Because a
packet is limited to 1400 octets, a snapshot holds at most **92** entities.

Every room runs its own game. The server sends one snapshot per tick to every member of
each InGame room, built from that room's world only, and to no other client. The `tick`
counters of two rooms are unrelated.

### 5.5. Disconnect (5) — C → S

Body: empty.

The client is leaving. The server MUST remove the client (and its ship, and its room
membership) immediately. There is no answer. Sending it is best effort: a client that
cannot send it is removed by the timeout of [section 7.5](#75-timeouts).

### 5.6. ServerFull (6) — S → C

Body: empty.

Answer to `Connect` when the server already has 16 clients. See
[section 7.3](#73-error-packets).

### 5.7. RoomListRequest (7) — C → S

Body: empty.

Asks for the list of rooms. The server answers with `RoomList`.

### 5.8. RoomList (8) — S → C

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | count | `u8` | Number of rooms that follow. |
| 1 | rooms | RoomInfo[count] | See below. |

Each RoomInfo is 5 octets:

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | roomId | `u16` | Room ID. |
| 2 | players | `u8` | Number of members in the room. |
| 3 | maxPlayers | `u8` | Capacity of the room (1 to 4). |
| 4 | phase | `u8` | Room phase. |

### 5.9. RoomCreate (9) — C → S

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | maxPlayers | `u8` | Capacity of the new room. MUST be between 1 and 4. |

Creates a room and makes the sender its owner and first member. Answered by `RoomState`
on success, `RoomError` otherwise.

### 5.10. RoomJoin (10) — C → S

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | roomId | `u16` | Room to join. |

Answered by `RoomState` on success, `RoomError` otherwise. A client that is already
member of another room leaves it first.

### 5.11. RoomLeave (11) — C → S

Body: empty.

Leaves the current room. If the room was InGame, the client's ship is destroyed. There is
no answer; the other members receive a new `RoomState`. If the client receives a
`RoomState` of the room it left, its `RoomLeave` was lost: it MUST send `RoomLeave` again
and ignore that `RoomState`.

### 5.12. Ready (12) — C → S

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | ready | `bool` | 1 if the player is ready to start, 0 otherwise. |

Sets the ready flag of the sender in its room. It *sets* a value (it does not toggle it),
so it can be repeated safely. When every member of a Waiting room is ready, the server
starts the game.

### 5.13. RoomState (13) — S → C

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | roomId | `u16` | Room ID. |
| 2 | ownerClientId | `u32` | Client ID of the room owner. |
| 6 | maxPlayers | `u8` | Capacity of the room (1 to 4). |
| 7 | phase | `u8` | Room phase. |
| 8 | level | `u8` | Level the game starts at, 1 to 4. Chosen by the owner (see 5.15). |
| 9 | count | `u8` | Number of members that follow. MUST be at most 4. |
| 10 | members | Member[count] | See below. |
| 10 + 10 × count | scene | `string8` | Name of the scene the server is running (for example `lobby`, `level1`, `gameover`). The client SHOULD display the matching scene. Empty if none. |

Each Member is 10 octets:

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | clientId | `u32` | Client ID of the member. |
| 4 | slot | `u8` | Player slot, 0 to 3. Decides where the ship spawns. |
| 5 | ready | `bool` | Ready flag of the member. |
| 6 | shipNetId | `u32` | Net ID of the member's ship while InGame, 0 otherwise. A client finds its own ship by looking for its own client ID here. |

### 5.14. RoomError (14) — S → C

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | code | `u8` | Error code, see [section 7.3](#73-error-packets). |

### 5.15. SelectLevel (15) — C → S

| Offset | Field | Type | Description |
|---|---|---|---|
| 0 | level | `u8` | Level the game will start at, 1 to 4. |

Sets the starting level of the sender's room. Only the room **owner** can choose, and only
while the room is Waiting. Like `Ready`, it *sets* a value, so it can be repeated safely.
The new level is announced to every member in the next `RoomState`. A new room starts at
level 1, and the level stays the same when the owner changes or a game ends.

## 6. Protocol Operation

### 6.1. Session overview

```text
   Client                                                   Server
     |                                                         |
     |-- Connect ------------------------------------------->  |  repeated every 500 ms
     |  <------------------------------- Welcome(clientId) --  |  (or ServerFull)
     |                                                         |
     |-- RoomListRequest ----------------------------------->  |  repeated every 500 ms
     |  <------------------------------------------ RoomList --|  while in no room
     |                                                         |
     |              [ the user picks a room in the list ]      |
     |-- RoomJoin(roomId) or RoomCreate(maxPlayers) -------->  |  repeated every 500 ms
     |  <------------------------------ RoomState / RoomError -|
     |                                                         |
     |-- SelectLevel(level) -------------------------------->  |  owner only, repeated
     |                                                         |  every 500 ms until the
     |                                                         |  RoomState shows it
     |-- Ready(1) ------------------------------------------>  |  repeated every 500 ms
     |  <----------------------------------------- RoomState --|  every change + every 500 ms
     |                                                         |
     |              [ all members ready: phase = InGame ]      |
     |                                                         |
     |-- Input(sequence, keys) ----------------------------->  |  60 per second
     |  <---------------- Snapshot(tick, ackInput, entities) --|  60 per second
     |                                                         |
     |              [ every ship destroyed: phase = Waiting ]  |
     |  <----------------------------------------- RoomState --|
     |                                                         |
     |-- RoomLeave ----------------------------------------->  |  back to the room list
     |-- Disconnect ---------------------------------------->  |  on quit, best effort
```

### 6.2. Client states

| State | Enters when | Sends |
|---|---|---|
| Connecting | Start, or after a server timeout. | `Connect` every 500 ms. |
| Main menu | `Welcome` received, or the client left its room. | `RoomListRequest` every 500 ms. When the user picks a room, `RoomJoin`; when the user asks for a new room, `RoomCreate`. The chosen request is repeated every 500 ms until a `RoomState` or a `RoomError` answers it. |
| In room (Waiting) | `RoomState` containing its own client ID with phase Waiting. | `Ready` with the current choice every 500 ms. The owner also sends `SelectLevel` with its choice every 500 ms until a `RoomState` carries it, and before `Ready` so that the game cannot start at the previous level. |
| In game | `RoomState` with phase InGame and a non-zero `shipNetId` for itself. | `Input` every tick. |

A client returns to *In room* when it receives a `RoomState` with phase Waiting, to
*Main menu* when the user leaves the room (`RoomLeave`, from *In room* or *In game*), and
to *Connecting* on timeout. A client SHOULD send `Disconnect` before closing.

### 6.3. Lobby rules (server side)

- A server accepts at most **16** clients at the same time.
- A room holds at most **4** players. Each member gets the lowest free slot (0 to 3).
- The server hosts several rooms at the same time, and every room runs its own game
  independently: its own entities, level and net IDs. A client only sees the world of its
  own room. The server MAY limit the number of rooms; the reference server hosts at most
  **8**.
- `RoomCreate` from a client that is already in a room, or `RoomJoin` of the room the
  client is already in, MUST be answered with the current `RoomState` (no error).
- When the owner leaves, the member with the lowest client ID becomes the owner.
- When every member of a Waiting room is ready, the server spawns one ship per member,
  sets the phase to InGame, starts the game at the room's `level`, and sends `RoomState`.
- When every ship is destroyed, the room goes back to Waiting, every ready flag is
  cleared, and the server sends `RoomState`.
- A room with no member left is deleted.
- The server sends `RoomState` to every member on every change of the room, and in any
  case every **500 ms**.

### 6.4. Game rules (server side)

- The server applies **at most one** `Input` per client per tick, in order of `sequence`.
  It MAY queue up to 4 early inputs; older ones are dropped when the queue is full. With no
  input to apply, the previous keys stay in effect.
- `ackInput` in a snapshot MUST be the `sequence` of the last input applied *before* the
  positions of the snapshot were computed. Clients rely on it to predict their own ship
  (they replay the inputs sent after `ackInput` on top of the received position).
- A ship moves by 2 units per tick on each axis whose key is held, and is kept inside the
  world.

## 7. Error Handling

RTNP never answers a malformed packet. Problems are handled in five ways: silent discard
(7.1, 7.2), explicit error packets (7.3), redundancy (7.4), timeouts (7.5) and version
checks (7.6).

### 7.1. Malformed packets

A receiver MUST silently discard a datagram, without answering and without changing any
state, when:

1. it is shorter than the 4-octet header;
2. the magic is not `0x5254`;
3. the version is not the receiver's version (see 7.6);
4. the type is not between 1 and 15;
5. its body is shorter than the fixed part of its type;
6. a `count` (or `string8` length) announces more data than the datagram actually
   contains. Receivers MUST check this **before** reading the elements, so that a forged
   count can never cause a read past the end of the datagram or a large allocation;
7. a room `phase` is not 0 or 1 (`RoomList`, `RoomState`), or the `level` of a `RoomState`
   is not between 1 and 4;
8. the member `count` of a `RoomState` is greater than 4.

Octets after the end of the body are ignored. An unknown entity type in a `Snapshot` does
not invalidate the packet; the client MAY ignore that entity.

### 7.2. Unexpected packets

These packets are well formed but make no sense in the current state. They MUST be
silently ignored:

| Situation | Behaviour |
|---|---|
| Any packet other than `Connect` from an endpoint that is not registered. | Dropped. The sender must `Connect` first. |
| A packet sent in the wrong direction (for example a `Snapshot` received by the server). | Dropped. |
| `Input` with a `sequence` that is not newer than the last one received (see 7.4). | Dropped. |
| `Input` from a client that has no ship (not in game, or ship destroyed). | Dropped. |
| `Ready` from a client that is in no room, or whose room is InGame. | Dropped. |
| `SelectLevel` from a client that is not the owner of a Waiting room, or with a level outside 1 to 4. | Dropped. |
| `Ready` with the value the member already has. | Dropped, no `RoomState` is sent for it. |
| `RoomLeave` from a client that is in no room. | Dropped. |
| `Input` from a client whose room is not InGame. | Dropped. |
| `Snapshot` received by a client that is not in game. | Dropped. |
| `RoomState` that does not list the receiving client. | Dropped. |

### 7.3. Error packets

The server reports the errors that the client can act on.

**ServerFull (6)** — sent in answer to `Connect` when 16 clients are already
connected. The client is **not** registered. The client SHOULD stop and tell the user;
it MAY try again later.

**RoomError (14)** — sent in answer to `RoomCreate` or `RoomJoin` when the request is
refused. The client's room membership does not change.

| Code | Name | Sent when | Recommended client reaction |
|---|---|---|---|
| 1 | RoomNotFound | `RoomJoin` names a room that does not exist. | Request the room list again. |
| 2 | RoomFull | `RoomJoin` names a room with no free slot. | Request the room list again, join another room or wait. |
| 3 | GameInProgress | `RoomJoin` names a room whose phase is InGame. | Wait and retry; the room becomes joinable when its game ends. |
| 4 | TooManyRooms | `RoomCreate` while the server already hosts its maximum number of rooms. | Request the room list and join an existing room. |
| 5 | InvalidParams | `RoomCreate` with `maxPlayers` outside 1 to 4. | Fix the request. This is a client bug. |

When several conditions apply, the server reports the first one of this order:
for `RoomCreate`, InvalidParams then TooManyRooms; for `RoomJoin`, RoomNotFound,
GameInProgress, then RoomFull. A client receiving an unknown code MUST treat it as a
generic lobby error.

### 7.4. Loss, duplication and reordering

UDP can lose, duplicate and reorder datagrams. RTNP never retransmits a packet; it relies
on **repeated state** instead:

| Packet | Lost | Duplicated or reordered |
|---|---|---|
| `Connect` / `Welcome` | `Connect` is repeated every 500 ms until answered. | A repeated `Connect` gets the same client ID. |
| `RoomListRequest`, `RoomCreate`, `RoomJoin`, `Ready`, `SelectLevel` | The client repeats the request of its current step every 500 ms. | Every lobby request is idempotent (see 6.3, 5.12 and 5.15). |
| `RoomState` | The server sends it again within 500 ms. | It carries the whole room state; the latest one received wins. |
| `Input` | The next input (one tick later) carries the current keys. A short Shoot press can be missed. | The server keeps the last `sequence` received and drops any input that is not newer. |
| `Snapshot` | The next snapshot (one tick later) carries the whole world. | The client keeps the last `tick` received and drops any snapshot that is not newer. |
| `RoomLeave` | The client receives a `RoomState` of the room it left and sends `RoomLeave` again (5.11). | Dropped, the client is already in no room. |
| `Disconnect` | The server removes the client after the timeout (7.5). | Dropped, the client is already gone. |

"Newer" is computed modulo 2³², so that it keeps working when a counter wraps: value
`a` is newer than `b` when `(a − b) mod 2³²` is between 1 and 2³¹ − 1.

### 7.5. Timeouts

- The server MUST remove a client from which it has received no valid packet for
  **5 seconds**. Its ship is destroyed and it leaves its room, exactly as if it had sent
  `Disconnect`.
- A client that has received no valid packet from the server for **5 seconds** MUST
  consider the connection lost, clear its world, and go back to the Connecting state.
  It may get a new client ID.
- The periodic packets of 7.4 (every tick in game, every 500 ms otherwise) keep both
  timers alive. A client MUST NOT stay silent for more than 5 seconds.

### 7.6. Version mismatch

The version field changes every time the layout of a packet changes. Peers with different
versions cannot talk: every packet is discarded by rule 7.1-3, so the client never
receives `Welcome` and stays in the Connecting state. A client SHOULD tell the user when
it has been connecting for a long time. The reference client does so after 5 seconds.

## 8. Security Considerations

RTNP is designed for games on a trusted local network. It provides **no**
authentication, encryption or integrity protection.

- **Spoofing.** A client is only identified by its source endpoint. Anyone who can send
  datagrams with that source address can act as that client. A client MUST ignore every
  datagram whose source is not the server endpoint it sends to.
- **Eavesdropping and tampering.** All traffic is in clear text.
- **Malformed input.** Receivers MUST apply every check of section 7.1. No field of a
  packet may be used as a size, index or count without first checking it against the
  bytes actually received and against the limits of section 9.
- **Resource exhaustion.** The server bounds every resource a client can create: 16
  clients, 4 players per room, 8 rooms (each with its own game world), 4 queued inputs
  per player.
  Unregistered endpoints get no answer except to `Connect`.
- **Amplification.** Answers to unauthenticated packets are small (`Welcome` is 8 octets
  for a 4-octet `Connect`; `ServerFull` is 4 octets), which limits the use of a server as
  a reflector.

A deployment on the public Internet SHOULD add a handshake that proves the client owns
its address, and SHOULD rate-limit `Connect`.

## 9. Constants

| Name | Value |
|---|---|
| Magic | `0x5254` |
| Protocol version | `7` |
| Levels | 4 |
| Default UDP port | `4242` |
| Tick rate | 60 ticks per second |
| Maximum packet size | 1400 octets |
| Header size | 4 octets |
| Maximum connected clients | 16 |
| Maximum players per room | 4 |
| Maximum rooms (reference server) | 8 |
| Maximum entities per snapshot | 92 |
| Maximum scene name length | 255 octets |
| World size | 800 × 450 units |
| Ship speed | 2 units per tick |
| Repeat interval (Connect, lobby requests, RoomState) | 500 ms |
| Timeout (both sides) | 5 s |
| Input queue per player | 4 |

## 10. Examples

All octets in hexadecimal.

**Connect**

```text
54 52 07 01
└─┬─┘ │  └─ type 1 (Connect)
  │   └──── version 7
  └──────── magic 0x5254, little-endian
```

**Welcome**, client ID 3:

```text
54 52 07 02  03 00 00 00
```

**Input**, sequence 258, Right + Shoot held (`0x08 | 0x10 = 0x18`):

```text
54 52 07 03  02 01 00 00  18
```

**RoomError**, code 2 (RoomFull):

```text
54 52 07 0E  02
```

**Snapshot**, tick 600, ackInput 590, one Player ship (net ID 1) at x = 10.0, y = 80.0:

```text
54 52 07 04                 header
58 02 00 00                 tick      = 600
4E 02 00 00                 ackInput  = 590
01 00                       count     = 1
01 00 00 00  01             netId = 1, type = 1 (Player)
00 00 20 41                 x = 10.0  (0x41200000)
00 00 A0 42                 y = 80.0  (0x42A00000)
00 64                       state = 0, health = 100
```
