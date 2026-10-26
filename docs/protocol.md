# RFC: R-Type Network Protocol (RTNP) version 3

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTNP-3                                 October 2026
Category: Standards Track
Obsoletes: RTNP-1, RTNP-2

                  The R-Type Network Protocol -- Version 3
```

## Status of This Memo

This document specifies the protocol spoken between `r-type_server` and
`r-type_client`, version **3** (the `VERSION` byte of every packet). It is the
reference for anyone who wants to write a new client or server: an
implementation that follows this document can play with the existing ones.

The source of truth in the code is `R-type/common/src/Protocol.hpp` and
`R-type/common/src/Protocol.cpp`. If this document and the code disagree, the
code wins and this document must be fixed.

## Abstract

RTNP is a binary, datagram-oriented protocol over UDP. A client connects to an
authoritative server, finds or creates a room in a lobby, and then plays: it
sends its keyboard state 60 times per second and the server sends back the
position of every entity in the world 60 times per second. RTNP has no
retransmission layer; it is built so that losing any datagram is harmless,
because the next one carries the same or newer information.

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions and Terminology](#2-conventions-and-terminology)
3. [Transport](#3-transport)
4. [Data Encoding](#4-data-encoding)
5. [Packet Header](#5-packet-header)
6. [Packet Definitions](#6-packet-definitions)
7. [Session Lifecycle](#7-session-lifecycle)
8. [Lobby Behavior](#8-lobby-behavior)
9. [Game Behavior](#9-game-behavior)
10. [Timers and Unreliable Delivery](#10-timers-and-unreliable-delivery)
11. [Error Handling](#11-error-handling)
12. [Security Considerations](#12-security-considerations)
13. [Constants and Registries](#13-constants-and-registries)
14. [Examples](#14-examples)
15. [Appendix A: Writing a New Client](#15-appendix-a-writing-a-new-client)
16. [Appendix B: Game Simulation Reference](#16-appendix-b-game-simulation-reference)

## 1. Introduction

R-Type is a multiplayer horizontal shoot'em up. The **server** runs the whole
game (movement, collisions, enemies, damage) and has the final word on
everything. The **client** shows the world and reads the keyboard; it never
decides anything that changes the game for others.

The protocol has two phases:

- **Lobby phase.** The client connects, receives an identifier, lists rooms,
  joins or creates one, and says when it is ready.
- **Game phase.** When every member of a room is ready, the server starts the
  game. Clients send inputs; the server sends world snapshots. When every ship
  is destroyed, the room goes back to the lobby phase.

## 2. Conventions and Terminology

The key words "MUST", "MUST NOT", "REQUIRED", "SHALL", "SHALL NOT", "SHOULD",
"SHOULD NOT", "RECOMMENDED", "MAY", and "OPTIONAL" in this document are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

| Term | Meaning |
|---|---|
| Client | A program that connects to the server to play. Identified by its UDP endpoint (IP address + port). |
| Server | The authoritative program that runs the lobby and the game. |
| Client ID | A `u32` given by the server in `Welcome`. Never `0`. |
| Room | A group of 1 to 4 clients that play one game together. Identified by a `u16` Room ID, never `0`. |
| Slot | A player's position in a room, `0` to `3`. It decides the spawn position and the ship's color. |
| Entity | Anything that exists in the game world: ship, enemy, missile. |
| Net ID | A `u32` that identifies one entity, the same on the server and on every client. Never `0`; `0` means "no entity". |
| Tick | One step of the server simulation. There are 60 ticks per second. |
| Snapshot | The state of every replicated entity at one tick. |
| C → S / S → C | Sent by the client to the server / by the server to the client. |

## 3. Transport

1. All RTNP traffic **MUST** use UDP. There is no TCP channel.
2. The server listens on one UDP port, **4242** by default (`r-type_server [port]`).
3. Each RTNP packet is exactly **one** UDP datagram. A packet is never split
   over several datagrams, and a datagram never holds more than one packet.
4. A sender **MUST NOT** send a datagram with more than **1400** bytes of
   payload (`MAX_PACKET`). This keeps packets under the usual Internet MTU so
   they are not fragmented.
5. A receiver **MUST** accept datagrams of up to 1400 bytes. The reference
   implementation reads into a 1500-byte buffer.
6. The reference implementation uses IPv4 only.

The server knows a client only by its source endpoint. A client **MUST** send
every packet from the same local port during its whole session; changing port
makes the server see a new, unknown client.

## 4. Data Encoding

RTNP is a binary protocol. Every field is written byte by byte at a fixed
offset; there is no padding, no alignment, and no text.

| Type | Size | Encoding |
|---|---|---|
| `u8` | 1 | Unsigned integer. |
| `u16` | 2 | Unsigned integer, **little-endian** (least significant byte first). |
| `u32` | 4 | Unsigned integer, **little-endian**. |
| `f32` | 4 | IEEE-754 binary32 float. Its 32 bits are sent as a little-endian `u32`. |
| `bool` | 1 | `u8`: `0` is false, any other value is true. Senders **MUST** send `0` or `1`. |

!!! warning
    Implementations **MUST NOT** send a C/C++ struct straight from memory
    (`memcpy`, `reinterpret_cast`). Compilers add padding and machines differ
    in byte order, so the bytes would not match this specification on every
    platform.

**Sequence comparison.** `Input.Sequence` and `Snapshot.Tick` are `u32`
counters that only go up and may wrap around after `2^32 - 1`. To compare two
of them, an implementation **MUST** use serial-number arithmetic
(as in [RFC 1982](https://www.rfc-editor.org/rfc/rfc1982)):

> `a` is newer than `b` if and only if `(int32)(a - b) > 0`, where the
> subtraction is done on `u32` and the result is read as 
        run: |
          sudo apt-get update
          sudo apt-get install -y clang ninja-build pkg-config \
            libx11-dev libxrandr-dev libxcursor-dev libxi-dev libxext-dev \
            libudev-dev libgl1-mesa-dev autoconf autoconf-archive automake libtool

      - name: Set up vcpkg
        id: vcpkg
        run: |
          git clone --depth 1 https://github.com/microsoft/vcpkg.git "$VCPKG_ROOT"
          "$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics
          mkdir -p "$VCPKG_DEFAULT_BINARY_CACHE"
          echo "sha=$(git -C "$VCPKG_ROOT" rev-parse HEAD)" >> "$GITHUB_OUTPUT"

      - name: Cache vcpkg packages
        uses: actions/cache@v4
        with:
          path: ${{ env.VCPKG_DEFAULT_BINARY_CACHE }}
          key: vcpkg-${{ runner.os }}-${{ matrix.preset }}-${{ hashFiles('vcpkg.json') }}-${{ steps.vcpkg.outputs.sha }}
          restore-keys: |
            vcpkg-${{ runner.os }}-${{ matrix.preset }}-${{ hashFiles('vcpkg.json') }}-
            vcpkg-${{ runner.os }}-${{ matrix.preset }}-

      - name: Configure
        run: cmake --preset ${{ matrix.preset }} -G Ninja

      - name: Build
        run: cmake --build --preset ${{ matrix.preset }} --parallel

      - name: Package
        if: matrix.preset == 'release'
        run: |
          mkdir -p dist/rtype
          find build/release -maxdepth 3 -type f \( -name r-type_server -o -name r-type_client \) \
            -exec cp {} dist/rtype/ \;
          cp -r assets README.md dist/rtype/
          tar -czf dist/rtype-linux-x64.tar.gz -C dist rtype

      - name: Upload build artifact
        if: matrix.preset == 'release'
        uses: actions/upload-artifact@v4
        with:
          name: rtype-linux-x64
          path: dist/rtype-linux-x64.tar.gz

  release:
    name: Publish release
    if: startsWith(github.ref, 'refs/tags/v')
    needs: [format, build]
    runs-on: ubuntu-24.04
    permissions:
      contents: write
    steps:
      - uses: actions/download-artifact@v4
        with:
          name: rtype-linux-x64

      - uses: softprops/action-gh-release@v2
        with:
          files: rtype-linux-x64.tar.gz
          generate_release_notes: true
a signed 32-bit integer.

## 5. Packet Header

Every packet starts with the same 4-byte header:

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      Magic = 0x5254 (LE)      |  Version = 3  |      Type     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Value |
|---|---|---|---|
| 0 | Magic | `u16` | `0x5254` ("RT"). On the wire: `54 52`. |
| 2 | Version | `u8` | `3` |
| 3 | Type | `u8` | Packet type, `1` to `14` (see [Section 13](#13-constants-and-registries)). |

A receiver **MUST** silently drop a datagram if:

- it is shorter than 4 bytes;
- the Magic is not `0x5254`;
- the Version is not `3`;
- the Type is not between `1` and `14`.

There is no version negotiation: a client and a server with different versions
simply ignore each other.

## 6. Packet Definitions

All offsets below are from the start of the datagram (the header is at
offset 0). Packets with no body are exactly 4 bytes long.

### 6.1. Overview

| Id | Name | Direction | Size (bytes) |
|---|---|---|---|
| 1 | `Connect` | C → S | 4 |
| 2 | `Welcome` | S → C | 8 |
| 3 | `Input` | C → S | 9 |
| 4 | `Snapshot` | S → C | 14 + 13 × N (at most 1392) |
| 5 | `Disconnect` | C → S | 4 |
| 6 | `ServerFull` | S → C | 4 |
| 7 | `RoomListRequest` | C → S | 4 |
| 8 | `RoomList` | S → C | 5 + 5 × N |
| 9 | `RoomCreate` | C → S | 5 |
| 10 | `RoomJoin` | C → S | 6 |
| 11 | `RoomLeave` | C → S | 4 |
| 12 | `Ready` | C → S | 5 |
| 13 | `RoomState` | S → C | 13 + 10 × N (at most 53) |
| 14 | `RoomError` | S → C | 5 |

### 6.2. Connect (1) — C → S

No body. Asks the server for a Client ID.

The server answers with `Welcome` or `ServerFull`. If the sender is already
connected, the server answers `Welcome` again with the **same** Client ID, so
the client can safely repeat `Connect`.

### 6.3. Welcome (2) — S → C

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 2)                        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                           Client ID                           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Client ID | `u32` | The identifier of this client. Starts at `1`; never reused while the server runs. |

### 6.4. Input (3) — C → S

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 3)                        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                            Sequence                           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      Keys     |
+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Sequence | `u32` | Increases by 1 for each `Input` the client sends. The reference client starts at `1`. |
| 8 | Keys | `u8` | Bit field of the keys held down during this tick. |

Keys bits (bit 0 is the least significant):

| Bit | Mask | Key |
|---|---|---|
| 0 | `0x01` | Up |
| 1 | `0x02` | Down |
| 2 | `0x04` | Left |
| 3 | `0x08` | Right |
| 4 | `0x10` | Shoot |
| 5–7 | | Reserved. Senders **MUST** set them to `0`; receivers **MUST** ignore them. |

One `Input` describes **one server tick**. See [Section 9.1](#91-inputs).

### 6.5. Snapshot (4) — S → C

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 4)                        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                              Tick                             |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                           Ack Input                           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|             Count             |     Entity State 0 ...        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Tick | `u32` | Server tick of this snapshot. Increases by 1 every tick (60 per second). |
| 8 | Ack Input | `u32` | Sequence of the last `Input` from **this** client that the server applied, or `0` if none. |
| 12 | Count | `u16` | Number of Entity States that follow. |
| 14 | Entity States | 13 × Count | One Entity State per replicated entity. |

Each **Entity State** is 13 bytes:

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                             Net ID                            |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      Type     |                     X ...                     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     ... X     |                     Y ...                     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     ... Y     |
+-+-+-+-+-+-+-+-+
```

| Offset (in entry) | Field | Type | Description |
|---|---|---|---|
| 0 | Net ID | `u32` | Identifier of the entity. |
| 4 | Type | `u8` | Entity type (see [Section 13.4](#134-entity-types)). |
| 5 | X | `f32` | Horizontal position of the entity's top-left corner, in world units. |
| 9 | Y | `f32` | Vertical position of the entity's top-left corner, in world units. |

A snapshot is a **complete** picture of the world: an entity that was in the
previous snapshot and is not in this one has been destroyed.

The server sends at most **106** entities (`MAX_SNAPSHOT_ENTITIES`, so that the
packet fits in 1400 bytes). If the world holds more, the extra entities are
left out and clients will see them as destroyed. A receiver **MUST** still
accept any Count whose entries fit in the datagram.

### 6.6. Disconnect (5) — C → S

No body. The client is leaving. The server removes it from its room (its ship
is destroyed) and forgets it. There is no answer. Sending it is best effort: a
client that disappears without it is dropped after the timeout
([Section 10](#10-timers-and-unreliable-delivery)).

### 6.7. ServerFull (6) — S → C

No body. Answer to `Connect` when the server already has 16 clients. The
client **SHOULD** stop trying to connect.

### 6.8. RoomListRequest (7) — C → S

No body. Asks for the list of rooms. The server answers with `RoomList`.

### 6.9. RoomList (8) — S → C

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 8)                        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     Count     |               Room Info 0 ...                 |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Count | `u8` | Number of Room Infos that follow (0 to 255). |
| 5 | Room Infos | 5 × Count | One per room. |

Each **Room Info** is 5 bytes:

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|            Room ID            |    Players    |  Max Players  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     Phase     |
+-+-+-+-+-+-+-+-+
```

| Offset (in entry) | Field | Type | Description |
|---|---|---|---|
| 0 | Room ID | `u16` | Identifier of the room. |
| 2 | Players | `u8` | Number of members now. |
| 3 | Max Players | `u8` | Room capacity, 1 to 4. |
| 4 | Phase | `u8` | `0` Waiting, `1` InGame. Any other value makes the whole packet invalid. |

### 6.10. RoomCreate (9) — C → S

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 9)                        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|  Max Players  |
+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Max Players | `u8` | Capacity of the new room. **MUST** be 1 to 4. |

Creates a room and puts the sender in it. Answer: `RoomState` or `RoomError`
(see [Section 8.2](#82-requests)).

### 6.11. RoomJoin (10) — C → S

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 10)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|            Room ID            |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Room ID | `u16` | Room to join. |

Answer: `RoomState` or `RoomError`.

### 6.12. RoomLeave (11) — C → S

No body. The sender leaves its room. If it was playing, its ship is destroyed.
The sender gets no answer; the members still in the room get a `RoomState`.

### 6.13. Ready (12) — C → S

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 12)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     Ready     |
+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Ready | `bool` | The sender's ready state. It **sets** the value; it does not toggle it. |

### 6.14. RoomState (13) — S → C

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 13)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|            Room ID            |      Owner Client ID ...      |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      ... Owner Client ID      |  Max Players  |     Phase     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|     Count     |                 Member 0 ...                  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Room ID | `u16` | Identifier of the room. |
| 6 | Owner Client ID | `u32` | Client ID of the room owner. |
| 10 | Max Players | `u8` | Room capacity, 1 to 4. |
| 11 | Phase | `u8` | `0` Waiting, `1` InGame. Any other value makes the packet invalid. |
| 12 | Count | `u8` | Number of Members, 0 to 4. More than 4 makes the packet invalid. |
| 13 | Members | 10 × Count | One per member. |

Each **Member** is 10 bytes:

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                           Client ID                           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      Slot     |     Ready     |        Ship Net ID ...        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|        ... Ship Net ID        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Offset (in entry) | Field | Type | Description |
|---|---|---|---|
| 0 | Client ID | `u32` | The member. |
| 4 | Slot | `u8` | 0 to 3. |
| 5 | Ready | `bool` | Whether the member is ready. |
| 6 | Ship Net ID | `u32` | Net ID of the member's ship during a game, `0` if it has none. |

A client finds **its own ship** by looking for its Client ID in the Members
and reading Ship Net ID.

### 6.15. RoomError (14) — S → C

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Header (type 14)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|      Code     |
+-+-+-+-+-+-+-+-+
```

| Offset | Field | Type | Description |
|---|---|---|---|
| 4 | Code | `u8` | Why the request failed (see [Section 13.3](#133-room-error-codes)). |

## 7. Session Lifecycle

### 7.1. Client States

```mermaid
stateDiagram-v2
    [*] --> Connecting
    Connecting --> Connected: Welcome
    Connecting --> [*]: ServerFull
    Connected --> InRoom: RoomState containing my Client ID
    InRoom --> InGame: RoomState with Phase = InGame
    InGame --> InRoom: RoomState with Phase = Waiting (game over)
    InRoom --> Connected: RoomLeave sent
    Connected --> Connecting: 5 s without any packet
    InRoom --> Connecting: 5 s without any packet
    InGame --> Connecting: 5 s without any packet
```

| State | The client sends | The client expects |
|---|---|---|
| Connecting | `Connect` every 500 ms | `Welcome` or `ServerFull` |
| Connected (no room) | `RoomListRequest` every 500 ms, then `RoomJoin` or `RoomCreate` | `RoomList`, `RoomState`, `RoomError` |
| InRoom (Waiting) | `Ready` every 500 ms with its current ready value | `RoomState` (at least every 500 ms) |
| InGame | `Input` 60 times per second | `Snapshot` every tick, `RoomState` every 500 ms |
| Leaving | `Disconnect` once | nothing |

### 7.2. Full Exchange

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server
    C->>S: Connect (every 500 ms until answered)
    S->>C: Welcome(clientId)   or ServerFull
    C->>S: RoomListRequest (every 500 ms while in no room)
    S->>C: RoomList
    C->>S: RoomJoin(roomId)   or RoomCreate(maxPlayers)
    S->>C: RoomState   or RoomError
    C->>S: Ready(1) (every 500 ms while waiting)
    Note over S: every member ready:<br/>ships spawned
    S->>C: RoomState(phase = InGame, shipNetId)
    loop 60 times per second
        C->>S: Input(sequence, keys)
        S->>C: Snapshot(tick, ackInput, entities)
    end
    Note over S: every ship destroyed
    S->>C: RoomState(phase = Waiting, nobody ready)
    C->>S: Disconnect (on quit)
```

## 8. Lobby Behavior

### 8.1. Limits

| Limit | Value |
|---|---|
| Connected clients per server | 16 |
| Players per room | 1 to 4 |
| Rooms hosted at the same time | 1 (reference server) |

A client **MUST NOT** assume there is only one room: it **MUST** read the
Room ID from `RoomList` and `RoomState`.

### 8.2. Requests

The server handles lobby requests as follows. A request from an endpoint that
has not received a `Welcome` is dropped.

| Request | Condition | Server answer |
|---|---|---|
| `RoomListRequest` | always | `RoomList` with every room. |
| `RoomCreate` | sender already in a room | `RoomState` of that room (nothing is created). |
| | Max Players not in 1–4 | `RoomError(5)` |
| | room limit reached | `RoomError(4)` |
| | otherwise | Room created, sender is its owner and takes slot 0; `RoomState` to the room. |
| `RoomJoin` | sender already in that room | `RoomState` of that room. |
| | no such room | `RoomError(1)` |
| | room is InGame | `RoomError(3)` |
| | room is full | `RoomError(2)` |
| | otherwise | Sender leaves its current room if any, joins with the lowest free slot; `RoomState` to the room. |
| `RoomLeave` | sender in a room | Sender removed; `RoomState` to the remaining members. |
| `Ready` | sender in a Waiting room, value changed | Value stored. If every member is now ready, the game starts ([Section 8.3](#83-room-state-changes)); `RoomState` to the room. |
| | otherwise | Ignored. |

Every request is **idempotent**: sending it twice has the same effect as
sending it once. This is what lets clients repeat requests safely
([Section 10](#10-timers-and-unreliable-delivery)).

### 8.3. Room State Changes

The server sends `RoomState` to every member of a room:

- after any change (join, leave, ready, game start, game end);
- every 500 ms, even without change.

Other rules:

- **Owner.** The creator owns the room. When the owner leaves, the member with
  the lowest Client ID becomes the owner.
- **Game start.** When every member of a Waiting room is ready, the server
  spawns one ship per member, sets each member's Ship Net ID, and sets the
  Phase to InGame.
- **Member leaving.** A member that leaves (by `RoomLeave`, `Disconnect`, or
  timeout) loses its ship. The game goes on for the others. If the remaining
  members are all ready in a Waiting room, the game starts.
- **Game end.** When no member has a ship any more, the server destroys every
  entity, sets the Phase to Waiting, and sets every member to not ready.
- **Empty room.** A room with no members is deleted.
- Room IDs start at `1` and never take the value `0`.

## 9. Game Behavior

### 9.1. Inputs

1. While its room is InGame, the client **MUST** send one `Input` per server
   tick (60 per second), with the keys held during that tick and a Sequence one
   higher than the previous one.
2. If the client fell behind (for example after a slow frame), it **SHOULD**
   send the missed `Input`s at once, up to 5.
3. The server drops an `Input` whose Sequence is not newer than the last one it
   accepted from that client ([Section 4](#4-data-encoding)). This is reset
   when a game starts, so the first `Input` of a game is always accepted.
4. The server queues the accepted `Input`s (at most 4; the oldest is dropped
   when full) and applies **one per tick**. If the queue is empty, the previous
   keys stay held.
5. A missile is fired when Shoot goes from released to pressed. Holding Shoot
   does not fire again.

### 9.2. Snapshots

1. During a game, at the end of every tick, the server sends a `Snapshot` to
   each member of the room. Ack Input is computed per client.
2. A client **MUST** drop a `Snapshot` whose Tick is not newer than the last
   one it applied (reordered or duplicated datagram).
3. A client **MUST** consider every entity missing from the latest snapshot as
   destroyed. This includes its own ship.
4. Tick keeps counting between games; a client **MUST NOT** expect it to start
   at `0`.

### 9.3. Ack Input and Prediction

Ack Input tells the client which of its inputs are already included in the
positions of this snapshot. The server guarantees that a ship's position in a
snapshot is the result of exactly the inputs up to Ack Input.

A client **MAY** use this to move its own ship immediately (client-side
prediction):

1. Apply each input locally as soon as it is sent, and keep it in a list.
2. On each snapshot, remove from the list every input whose Sequence is not
   newer than Ack Input.
3. Take the server position of the ship and apply the inputs left in the list.
   The result is the corrected predicted position.

To predict without errors, the client **MUST** move the ship exactly like the
server does ([Appendix B](#16-appendix-b-game-simulation-reference)).

## 10. Timers and Unreliable Delivery

UDP may lose, duplicate, or reorder datagrams. RTNP handles this **without
retransmission**: every message is either sent again periodically or replaced
by a newer one.

| Timer | Value | Rule |
|---|---|---|
| Tick | 1/60 s | Server simulation step; `Input` and `Snapshot` rate. |
| Connect retry | 500 ms | Client resends `Connect` until it gets `Welcome`. |
| Lobby retry | 500 ms | Client resends the request of its current step (`RoomListRequest`, or `Ready`). |
| Room state | 500 ms | Server resends `RoomState` to every member of every room. |
| Client timeout | 5 s | Server forgets a client it has not heard from (ship destroyed, room left). |
| Server timeout | 5 s | Client that has not heard from the server goes back to Connecting. |

| Problem | How RTNP handles it |
|---|---|
| Lost packet | The next periodic packet replaces it. `Input` and `Snapshot` are sent every tick; lobby packets every 500 ms. |
| Duplicated packet | Requests are idempotent; `Input` and `Snapshot` with an old counter are dropped. |
| Reordered packet | `Input.Sequence` and `Snapshot.Tick` are compared with serial-number arithmetic; older ones are dropped. |
| Silent peer | Both sides time out after 5 s. |

**Keep-alive.** Any valid packet from a known client resets its timeout on the
server, and any valid packet from the server resets the timeout on the client.
There is no dedicated keep-alive packet: the periodic packets above keep the
session alive. A client **MUST** therefore send at least one packet every 5 s
in every state (`Ready` repeats while waiting, `Input` while playing), or the
server will drop it.

## 11. Error Handling

1. A receiver **MUST** drop, without answering, any datagram that has a bad
   header ([Section 5](#5-packet-header)).
2. A receiver **MUST** drop a packet whose body is shorter than its fixed
   fields, or whose Count announces more entries than the bytes left in the
   datagram. It **MUST** check this **before** reserving memory for the
   entries.
3. Bytes after the end of a valid packet are ignored.
4. A packet of a type that the receiver never expects (for example a `Snapshot`
   sent to the server) is dropped.
5. The server drops every packet except `Connect` that comes from an endpoint
   that is not a connected client.
6. A malformed or unexpected packet **MUST NOT** crash the receiver, close the
   session, or change any state.
7. A receiver **SHOULD** ignore an Entity Type or Room Error Code it does not
   know instead of rejecting the packet.

Lobby failures are reported with `RoomError`; nothing else is ever answered
with an error.

## 12. Security Considerations

RTNP version 3 is designed for a LAN or a trusted network. It has **no
authentication and no encryption**.

- **Spoofing.** A client is identified only by its source IP and port. Anyone
  who can send datagrams with a forged source address can send inputs or lobby
  requests in another client's name, or disconnect it.
- **Eavesdropping.** All data, including Client IDs, is sent in clear.
- **Amplification.** Answers to unauthenticated requests are small: `Connect`
  (4 bytes) gets `Welcome` (8 bytes) or `ServerFull` (4 bytes). Large packets
  (`Snapshot`) only go to clients that are playing in a room.
- **Resource exhaustion.** Memory per peer is bounded: 16 clients at most, 4
  queued inputs per ship, entry counts checked against the datagram size, and
  the receive queue of the network module capped at 4096 datagrams.
- **Malformed input.** Every field is read with a bounds check; see
  [Section 11](#11-error-handling). The test suite (`ProtocolTests`) sends
  truncated packets and forged counts for every packet type.

A server exposed to the Internet **SHOULD** add an authentication step to the
connection and a check that the source of each packet matches the session.

## 13. Constants and Registries

### 13.1. Protocol Constants

| Name | Value |
|---|---|
| Magic | `0x5254` |
| Version | `3` |
| Default port | `4242` |
| Tick rate | 60 Hz |
| Max packet size | 1400 bytes |
| Max clients | 16 |
| Max players per room | 4 |
| Max entities per snapshot | 106 |
| World size | 800 × 450 units |

### 13.2. Packet Types

| Id | Name | Id | Name |
|---|---|---|---|
| 1 | `Connect` | 8 | `RoomList` |
| 2 | `Welcome` | 9 | `RoomCreate` |
| 3 | `Input` | 10 | `RoomJoin` |
| 4 | `Snapshot` | 11 | `RoomLeave` |
| 5 | `Disconnect` | 12 | `Ready` |
| 6 | `ServerFull` | 13 | `RoomState` |
| 7 | `RoomListRequest` | 14 | `RoomError` |

`0` and `15`–`255` are unassigned. Adding a packet type requires a new protocol
version.

### 13.3. Room Error Codes

| Code | Name | Meaning |
|---|---|---|
| 1 | RoomNotFound | No room with this Room ID. |
| 2 | RoomFull | The room has no free slot. |
| 3 | GameInProgress | The room is InGame; it cannot be joined now. |
| 4 | TooManyRooms | The server cannot host another room. |
| 5 | InvalidParams | A field of the request is out of range. |

### 13.4. Entity Types

| Type | Name |
|---|---|
| 1 | Player ship |
| 2 | Enemy |
| 3 | Player missile |

### 13.5. Room Phases

| Value | Name |
|---|---|
| 0 | Waiting |
| 1 | InGame |

## 14. Examples

All bytes are in hexadecimal.

**Connect** (4 bytes):

```
54 52 03 01
```

**Welcome**, Client ID 1 (8 bytes):

```
54 52 03 02  01 00 00 00
```

**Input**, Sequence 7, Right + Shoot (`0x08 | 0x10 = 0x18`) (9 bytes):

```
54 52 03 03  07 00 00 00  18
```

**RoomCreate**, Max Players 4 (5 bytes):

```
54 52 03 09  04
```

**RoomState**, room 1, owner 1, 4 players max, Waiting, one member (client 1,
slot 0, not ready, no ship) (23 bytes):

```
54 52 03 0d  01 00  01 00 00 00  04  00  01
01 00 00 00  00  00  00 00 00 00
```

**Snapshot**, tick 300, Ack Input 7, one ship (Net ID 1) at (10.0, 80.0)
(27 bytes):

```
54 52 03 04  2c 01 00 00  07 00 00 00  01 00
01 00 00 00  01  00 00 20 41  00 00 a0 42
```

`10.0` is `0x41200000` and `80.0` is `0x42a00000` in binary32, written
little-endian.

**Bandwidth.** A snapshot with 20 entities is 14 + 20 × 13 = 274 bytes, so
about 16.4 KB/s per client at 60 Hz (plus 28 bytes of IPv4 + UDP headers per
datagram). Inputs cost 9 × 60 = 540 B/s per client.

## 15. Appendix A: Writing a New Client

A minimal client that can play on the reference server:

1. Open a UDP socket and keep it (and its local port) for the whole session.
2. Send `Connect` every 500 ms until `Welcome` arrives. Save the Client ID.
   Stop on `ServerFull`.
3. Send `RoomListRequest` every 500 ms. On `RoomList`, send `RoomJoin` for the
   first Waiting room with `Players < Max Players`, or `RoomCreate(4)` if the
   list is empty.
4. When a `RoomState` lists your Client ID, you are in the room. Send
   `Ready(1)` every 500 ms while the Phase is Waiting.
5. When a `RoomState` has Phase InGame, read your Ship Net ID from your Member
   entry. Start sending one `Input` every 1/60 s.
6. On each `Snapshot` newer than the last: create entities with a new Net ID,
   move the known ones, delete the ones that are missing. Draw them.
7. When a `RoomState` has Phase Waiting again, the game is over: clear the
   world and go back to step 4.
8. If nothing arrives for 5 s, go back to step 2. On quit, send `Disconnect`.

For smooth display, the reference client also draws other entities 100 ms in
the past, interpolating between two snapshots, and predicts its own ship
([Section 9.3](#93-ack-input-and-prediction)). Neither is required by the
protocol.

## 16. Appendix B: Game Simulation Reference

This appendix is informative. It describes what the reference server
simulates, so a client can predict and draw correctly.

- **Coordinates.** The world is 800 × 450 units. The origin is the top-left
  corner, X goes right, Y goes down. Positions are the top-left corner of the
  entity. The reference client draws one unit as one pixel.
- **Ship movement.** Each tick, the ship moves by 2 units in each held
  direction (Left: −X, Right: +X, Up: −Y, Down: +Y; diagonal moves add both),
  then is clamped to `0 ≤ X ≤ 800 − 34` and `0 ≤ Y ≤ 450 − 18`. The code is
  `rtype::applyMove()` in `R-type/common/src/Movement.hpp`.
- **Spawn.** The ship in slot `s` starts at `(10, 80 + 80 × s)`.

| Entity | Hitbox (W × H) | Speed (units per tick) | Life |
|---|---|---|---|
| Player ship | 34 × 18 | 2, from inputs | 3 |
| Enemy | 36 × 36 | −2 on X | 3 |
| Player missile | 16 × 4 | +7 on X | 1 |

- **Missiles** spawn at the ship position + (33, 8).
- **Enemies** spawn every 90 ticks (1.5 s) at X = 800 with a random Y.

These values are game rules, not protocol: they can change without a new
protocol version, as long as `applyMove()` stays the same on both sides.
