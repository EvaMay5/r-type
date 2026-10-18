# R-Type Network Protocol (RTNP v1)

Oct 17, 2026 · @Eva

## 1. Overview and transport choice

RTNP v1 is a binary, server-authoritative protocol carried entirely over **one UDP socket per peer**. No TCP connection is used, for lobby or game.

**Model.** The server owns the simulation (60 ticks/s). Clients only send inputs and render what the server tells them. Clients never send positions, damage or scores, so a modified client cannot cheat on game state.

**Why UDP for everything, and no TCP.** The subject tolerates a TCP side channel only with a strong justification. We found none that outweighs its cost:

- The lobby traffic (room list, join, ready) is small and rare. A thin reliability layer on UDP (section 4) delivers it reliably and in order.
- One socket means one NAT mapping, one address to validate, one parser and one hardening effort instead of two.
- A TCP stream needs framing, partial-read handling and per-connection buffers, which add attack surface (slowloris-style connections) with no gain for this game.
- Mixing TCP and UDP for the same session makes TCP congestion control interfere with UDP latency on the same link.

A TCP channel would only be reconsidered for bulk transfers (asset download, replays), which are out of scope for v1.

**Terminology.** *Peer*: client or server. *Packet*: one UDP datagram. *Message*: the typed payload inside a packet (one message per packet). *Tick*: one 1/60 s server simulation step. *Reliable*: retransmitted until acknowledged and delivered in order. *MUST / MUST NOT / SHOULD*: as in RFC 2119.

## 2. Encoding conventions

Every field is serialized explicitly, field by field, in **network byte order (big-endian)**. Implementations MUST NOT `memcpy` C++ structs onto the wire: padding, alignment and endianness differ between compilers and platforms.

| Type | Size (bytes) | Meaning |
| --- | --- | --- |
| u8 / i8 | 1 | unsigned / signed integer |
| u16 / i16 | 2 | big-endian, two's complement for signed |
| u32 | 4 | big-endian |
| u64 | 8 | big-endian |
| bool | 1 | 0 = false, 1 = true; any other value is malformed |
| str(N) | 1 + len | u8 length, then `len` bytes of UTF-8, no terminator; `len` ≤ N |
| pos | 2 | i16 world coordinate in 1/4 pixel (range ±8191.75 px) |
| vel | 2 | i16 speed in 1/16 pixel per tick |
|  |  |  |

**No floating point on the wire.** Positions and speeds use the fixed-point types above, so both sides decode identical values. The logical playfield is 1920 × 1080 px, origin top-left, x to the right, y down; entities may sit slightly outside it (spawning or leaving).

**Strings.** Player names: 1 to 16 bytes. Room names: 1 to 24 bytes. Allowed bytes: printable ASCII 0x20–0x7E (keeps rendering and validation simple). A string breaking these rules makes the whole message malformed.

**Size limits.**

- Maximum datagram: **1200 bytes** (header + payload). This stays under every common path MTU, so IP fragmentation never happens.
- Header: 22 bytes, so maximum payload: **1178 bytes**.
- Each opcode also has its own minimum and maximum payload size (section 6). Anything outside these bounds is dropped before parsing.

## 3. Packet header

Every datagram starts with the same 22-byte header, followed by exactly `payload_size` bytes of payload.

| Offset | Field | Type | Description |
| --- | --- | --- | --- |
| 0 | magic | u16 | Always `0x5254` ("RT"). Filters stray traffic. |
| 2 | version | u8 | Protocol version, `1` for this document. |
| 3 | opcode | u8 | Message type (section 6). |
| 4 | payload\_size | u16 | Payload length in bytes, 0–1178. MUST equal datagram size − 22. |
| 6 | flags | u8 | Bit 0 = RELIABLE. Bits 1–7 MUST be 0. |
| 7 | reserved | u8 | MUST be 0. |
| 8 | session\_token | u32 | Random non-zero token given in CONNECT\_ACCEPT; 0 only during the handshake. |
| 12 | seq | u16 | Sender's packet sequence number, +1 for every packet sent (wraps). |
| 14 | ack | u16 | Highest `seq` received from the peer. |
| 16 | ack\_bits | u32 | Bit *i* set = packet `ack − 1 − i` was received. |
| 20 | rel\_seq | u16 | Reliable ordering number if RELIABLE is set, else 0. |

```
 0               1               2               3
 0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7
+-------------------------------+---------------+---------------+
|          magic 0x5254         |    version    |    opcode     |
+-------------------------------+---------------+---------------+
|          payload_size         |     flags     |   reserved    |
+-------------------------------+---------------+---------------+
|                         session_token                         |
+-------------------------------+-------------------------------+
|              seq              |              ack              |
+-------------------------------+-------------------------------+
|                            ack_bits                           |
+-------------------------------+-------------------------------+
|            rel_seq            |  payload (payload_size bytes) ...
+-------------------------------+
```

The header has no checksum: the UDP checksum already covers corruption, and all fields are validated anyway (section 8). One packet carries exactly one message.

## 4. Reliability layer

UDP may lose, duplicate or reorder datagrams. RTNP handles this with two message classes: **unreliable** (inputs, snapshots: a newer one replaces a lost one) and **reliable** (lobby, entity destruction, scores, game over: must arrive once, in order).

**Sequence numbers and acks (every packet).**

- Each peer keeps a `seq` counter, incremented for every packet it sends, reliable or not.
- Every packet carries `ack` + `ack_bits`, acknowledging the last 33 packets received. Acks therefore ride for free on normal traffic.
- Comparisons handle wrap-around: `a` is newer than `b` if `(a > b && a − b ≤ 32768) || (a < b && b − a > 32768)`.
- An unreliable packet older than the newest one of the same opcode already processed is discarded (except snapshot parts of the same tick, see 7.3).

**Reliable messages (RELIABLE flag set).**

1. The sender assigns the next `rel_seq` (separate counter, starts at 1 after the handshake) and stores the packet in its send window.
2. If the packet's `seq` is not acknowledged after `max(50 ms, 1.5 × RTT)`, it is resent **with a new `seq` and the same `rel_seq`**. The window tracks which `seq` values map to which `rel_seq`.
3. The receiver delivers reliable messages strictly in `rel_seq` order. Messages ahead of the expected one are buffered (at most 64 ahead). Messages already delivered are duplicates: acknowledged again but not re-processed.
4. A packet that the receiver drops (malformed, too far ahead) MUST NOT be recorded as received, so it is never acknowledged.
5. The session state of a **reliable** message is checked when it is **delivered** (in `rel_seq` order), not when it arrives. A well-formed reliable message that is no longer allowed in the current state is acknowledged and ignored. Leaving it unacknowledged would block every later reliable message behind it until the 10 s timeout (example: a ROOM\_STATE still in flight when the client sends ROOM\_LEAVE, or a PLAYER\_READY arriving after the room moved to LOADING). Unreliable messages in the wrong state are simply dropped and not acknowledged.

**Limits.**

| Parameter | Value |
| --- | --- |
| Reliable messages in flight per peer | 64 |
| Pending reliable queue (not yet sent) | 256; overflow disconnects the peer |
| Receiver out-of-order buffer | 64 messages |
| Give up on one reliable message | 10 s without ack → disconnect (TIMEOUT) |
| Standalone ACK | sent if acks are pending and nothing else was sent for 33 ms |

The client can measure RTT from acked packets or from PING/PONG (section 5).

## 5. Connection lifecycle

The handshake uses a **stateless cookie**: the server allocates nothing until the client proves it can receive packets at its claimed address. This blocks IP spoofing, slot exhaustion and reflection attacks.

```
Client                                   Server
  | CONNECT_REQUEST  (nonce, 64 B padded) -->|  no state stored
  |<-- CONNECT_CHALLENGE (nonce, cookie)     |  cookie = H(secret, ip, port, nonce, time)
  | CONNECT_RESPONSE (nonce, cookie, name)-->|  verify cookie, allocate slot
  |<-- CONNECT_ACCEPT (token, client_id)     |  or CONNECT_REJECT (reason)
  | ... all further packets carry token ...  |
```

1. The client picks a random 64-bit `client_nonce` and sends CONNECT\_REQUEST, padded to a fixed 64-byte payload. The challenge (16 bytes) is smaller than the request, so the server can never be used to amplify traffic.
2. The server answers CONNECT\_CHALLENGE with `cookie = keyed_hash(server_secret, src_ip, src_port, client_nonce, time / 10 s)`, truncated to 64 bits (SipHash-2-4 or HMAC-SHA256). The cookie is accepted for the current and previous 10-second window.
3. The client sends CONNECT\_RESPONSE with the nonce, cookie and player name (also padded to 64 bytes).
4. The server recomputes the cookie. If valid and a slot is free, it creates the session with a random non-zero `session_token` and answers CONNECT\_ACCEPT. Otherwise CONNECT\_REJECT with a reason.
5. Lost handshake packets: the client resends its last handshake packet every 250 ms, giving up after 5 s. If the server receives a valid CONNECT\_RESPONSE for an endpoint already connected with the same nonce, it resends the same CONNECT\_ACCEPT (idempotent).

**Session binding.** After accept, a packet is accepted only if its `session_token` AND its source IP:port both match a session. Anything else is silently dropped.

**Keepalive.** Each peer sends PING every 1 s; the other answers PONG echoing its fields. RTT = now − `send_time_ms`, smoothed: `rtt = 0.875 × rtt + 0.125 × sample`.

**Timeout.** No valid packet from a peer for **10 s** → session closed (reason TIMEOUT). The server frees the slot and tells the room.

**Disconnect.** A peer leaving sends DISCONNECT (unreliable, 3 times, 50 ms apart) and closes the session immediately. The receiver closes on the first valid DISCONNECT.

## 6. Opcodes and session states

Opcodes are grouped by range: `0x01–0x0F` connection, `0x10–0x1F` lobby, `0x20–0x2F` game. Any opcode not listed here, `0x00` included, is invalid. The *States* column lists the client session states in which the message is accepted; outside them it is dropped. Payload sizes are exact bounds checked before parsing.

| Code | Name | Direction | Reliable | States | Payload (bytes) |
| --- | --- | --- | --- | --- | --- |
| 0x01 | CONNECT\_REQUEST | C→S | no | HANDSHAKE | 64 |
| 0x02 | CONNECT\_CHALLENGE | S→C | no | HANDSHAKE | 16 |
| 0x03 | CONNECT\_RESPONSE | C→S | no | HANDSHAKE | 64 |
| 0x04 | CONNECT\_ACCEPT | S→C | no | HANDSHAKE | 16 |
| 0x05 | CONNECT\_REJECT | S→C | no | HANDSHAKE | 9 |
| 0x06 | DISCONNECT | both | no | any connected | 1 |
| 0x07 | PING | both | no | any connected | 8 |
| 0x08 | PONG | both | no | any connected | 8 |
| 0x09 | ACK | both | no | any connected | 0 |
| 0x0A | ERROR | S→C | yes | any connected | 2 |
| 0x10 | ROOM\_LIST\_REQUEST | C→S | yes | LOBBY | 0 |
| 0x11 | ROOM\_LIST | S→C | yes | LOBBY | 1–481 |
| 0x12 | ROOM\_CREATE | C→S | yes | LOBBY | 3–26 |
| 0x13 | ROOM\_JOIN | C→S | yes | LOBBY | 2 |
| 0x14 | ROOM\_LEAVE | C→S | yes | ROOM, LOADING, IN\_GAME | 0 |
| 0x15 | ROOM\_STATE | S→C | yes | LOBBY, ROOM | 12–90 |
| 0x16 | PLAYER\_READY | C→S | yes | ROOM | 1 |
| 0x17 | GAME\_START | S→C | yes | ROOM → LOADING | 12–27 |
| 0x18 | GAME\_LOADED | C→S | yes | LOADING | 0 |
| 0x20 | PLAYER\_INPUT | C→S | no | IN\_GAME | 6–41 |
| 0x21 | WORLD\_SNAPSHOT | S→C | no | IN\_GAME | 12–1164 |
| 0x22 | ENTITY\_DESTROY | S→C | yes | IN\_GAME | 6–1001 |
| 0x23 | PLAYER\_STATUS | S→C | yes | IN\_GAME | 7 |
| 0x24 | GAME\_EVENT | S→C | yes | IN\_GAME | 5 |
| 0x25 | GAME\_OVER | S→C | yes | IN\_GAME | 7–22 |

**Session states** (kept by the server for each client, mirrored by the client):

- **HANDSHAKE**: no session yet; the server stores nothing.
- **LOBBY**: connected, not in a room.
- **ROOM**: in a room of 1–4 players, waiting. Enters on a successful ROOM\_CREATE or ROOM\_JOIN, leaves on ROOM\_LEAVE.
- **LOADING**: the game starts as soon as every player in the room is ready. The server sends GAME\_START, then waits for GAME\_LOADED from all players (at most 10 s; late players are removed from the room and receive ERROR (TIMEOUT, related\_opcode GAME\_LOADED), which sends them back to LOBBY). The client moves to IN\_GAME as soon as it has sent GAME\_LOADED; it starts sending PLAYER\_INPUT once the first WORLD\_SNAPSHOT arrives.
- **IN\_GAME**: snapshots flow. GAME\_OVER returns all players to ROOM with `ready` reset to 0.
- Any state: timeout or DISCONNECT closes the session. A player leaving mid-game has its ship destroyed; the game continues for the others.

&#91;embedded content: client session states · 5 states, 2 return paths\]

Only two transitions go backwards: GAME\_OVER (to ROOM) and ROOM\_LEAVE (to LOBBY).

ROOM\_STATE is also accepted in LOBBY: it is the reply to ROOM\_CREATE / ROOM\_JOIN, and receiving it is what moves the client from LOBBY to ROOM.

## 7. Message payloads

Fields are listed in wire order. Sizes are in bytes. "Padding" bytes SHOULD be sent as zero and are ignored on receipt.

### 7.1 Connection messages

| Message | Fields (in order) | Size |
| --- | --- | --- |
| CONNECT\_REQUEST | client\_nonce u64 · padding 56 | 64 |
| CONNECT\_CHALLENGE | client\_nonce u64 · cookie u64 | 16 |
| CONNECT\_RESPONSE | client\_nonce u64 · cookie u64 · name str(16) · padding to 64 | 64 |
| CONNECT\_ACCEPT | client\_nonce u64 · session\_token u32 · client\_id u16 · tick\_rate u8 (60) · snapshot\_rate u8 (30) | 16 |
| CONNECT\_REJECT | client\_nonce u64 · reason u8 | 9 |
| DISCONNECT | reason u8 | 1 |
| PING / PONG | ping\_id u32 · send\_time\_ms u32 (PONG echoes both) | 8 |
| ACK | (empty: only the header acks matter) | 0 |
| ERROR | code u8 · related\_opcode u8 | 2 |

The client ignores any handshake reply whose `client_nonce` does not match its own.

**Version mismatch.** A CONNECT\_REQUEST whose header `version` is not 1 gets a CONNECT\_REJECT (VERSION\_MISMATCH) with the server's version in the header, if the datagram holds at least 8 payload bytes for the nonce. It is the only packet answered despite a failed header check, and it is rate-limited (section 8).

**Reason and error codes** (shared by CONNECT\_REJECT, DISCONNECT and ERROR):

| Code | Name | Used when |
| --- | --- | --- |
| 0 | QUIT | peer left normally |
| 1 | VERSION\_MISMATCH | protocol versions differ |
| 2 | SERVER\_FULL | no free session slot |
| 3 | INVALID\_NAME | empty, too long or non-printable name |
| 4 | TIMEOUT | 10 s silence or reliable message never acked |
| 5 | KICKED\_MALFORMED | too many malformed packets |
| 6 | KICKED\_FLOOD | rate limit exceeded |
| 7 | SERVER\_SHUTDOWN | server stopping |
| 16 | ROOM\_NOT\_FOUND | ROOM\_JOIN on unknown id |
| 17 | ROOM\_FULL | room already has max\_players |
| 18 | GAME\_IN\_PROGRESS | room is in LOADING or IN\_GAME |
| 19 | INVALID\_ROOM\_PARAMS | bad room name or max\_players |
| 20 | TOO\_MANY\_ROOMS | server room limit (16) reached |

Unknown codes received by a client are displayed as "unknown error"; they never crash it.

### 7.2 Lobby messages

The server hosts at most 16 rooms of 1–4 players. Room ids are u16, never 0, not reused while the server runs.

| Message | Fields (in order) | Size |
| --- | --- | --- |
| ROOM\_LIST\_REQUEST | (empty) | 0 |
| ROOM\_LIST | count u8 (0–16) · count × { room\_id u16 · name str(24) · players u8 · max\_players u8 · state u8 (0 WAITING, 1 IN\_GAME) } | 1–481 |
| ROOM\_CREATE | name str(24) · max\_players u8 (1–4) | 3–26 |
| ROOM\_JOIN | room\_id u16 | 2 |
| ROOM\_LEAVE | (empty) | 0 |
| ROOM\_STATE | room\_id u16 · owner\_client\_id u16 · max\_players u8 · count u8 (1–4) · count × { client\_id u16 · slot u8 (0–3) · ready bool · name str(16) } | 12–90 |
| PLAYER\_READY | ready bool | 1 |
| GAME\_START | level\_id u8 · rng\_seed u32 · your\_slot u8 · count u8 (1–4) · count × { slot u8 · ship\_entity\_id u32 } | 12–27 |
| GAME\_LOADED | (empty) | 0 |

**Behaviour.**

- ROOM\_CREATE and ROOM\_JOIN succeed with a ROOM\_STATE (the client is now in ROOM) or fail with an ERROR (codes 16–20).
- The server sends ROOM\_STATE to every member whenever the room changes (join, leave, ready). It is always the full state, so a client never has to merge partial updates.
- When the owner leaves, the lowest remaining `client_id` becomes owner. An empty room is deleted.
- When all members are ready, the server sends GAME\_START. `slot` sets the ship colour and spawn lane. `rng_seed` lets clients run identical cosmetic effects (starfield, particles); it never drives gameplay, which stays on the server.

### 7.3 In-game messages

**PLAYER\_INPUT** (C→S, unreliable, sent every tick at 60 Hz)

| Field | Type | Notes |
| --- | --- | --- |
| count | u8 | 1–8 |
| inputs | count × { input\_seq u32 · buttons u8 } | newest first, `input_seq` strictly decreasing by 1 |

Button bits: 0 UP · 1 DOWN · 2 LEFT · 3 RIGHT · 4 FIRE (held; the server turns a long hold into a charged beam) · 5 FORCE (attach/detach the Force pod) · 6–7 reserved, masked out.

Each packet repeats the last 8 inputs, so up to 7 consecutive lost packets cost nothing. The server applies inputs with `input_seq` greater than the last one applied, one per tick, buffering at most 8. With no new input it repeats the previous buttons. An `input_seq` more than 120 ahead of the last applied one is malformed.

**WORLD\_SNAPSHOT** (S→C, unreliable, 30 Hz = every 2 ticks)

| Field | Type | Notes |
| --- | --- | --- |
| server\_tick | u32 | tick this state belongs to |
| last\_input\_seq | u32 | last input applied for *this* client (for prediction) |
| part | u8 | 0 … part\_count − 1 |
| part\_count | u8 | 1–8 |
| entity\_count | u16 | 0–72; payload MUST be exactly 12 + 16 × entity\_count |
| entities | entity\_count × 16 bytes | see below |

Entity record (16 bytes): entity\_id u32 · type u8 · variant u8 · flags u8 · hp u8 · x pos · y pos · vx vel · vy vel.

Flags: bit 0 INVULNERABLE (blinking after respawn) · bit 1 CHARGING · bit 2 HIT\_FLASH · bits 3–7 ignored.

| Type | Entity | variant means |
| --- | --- | --- |
| 0 | PLAYER\_SHIP | slot (colour) |
| 1 | FORCE\_POD | owner slot |
| 2 | PLAYER\_SHOT | — |
| 3 | CHARGED\_BEAM | charge level 1–5 |
| 16–31 | enemies (16 FLYER, 17 WALKER, 18 TURRET, 19 SNAKE\_SEGMENT) | animation frame |
| 32 | ENEMY\_SHOT | — |
| 48 | POWER\_UP | 0 speed, 1 Force, 2 laser |
| 64 | OBSTACLE | tile id |
| 96 / 97 | BOSS / BOSS\_PART | boss id / part id |

Snapshot rules:

- Every record is the **absolute** state of an entity. Each part stands alone: lost parts only mean those entities keep their previous state for one update.
- A snapshot (or part) with a `server_tick` older than the newest tick applied is dropped. Parts of the newest tick are all applied.
- An unknown `entity_id` creates the entity. A type the client does not know is ignored, never a crash.
- Entities missing from updates are extrapolated with their velocity for up to 250 ms, then frozen.
- The server spreads entities over as many parts as needed (72 per part, at most 576 per tick); the local player's ship is always in part 0.

**Other in-game messages** (all S→C, reliable)

| Message | Fields (in order) | Size |
| --- | --- | --- |
| ENTITY\_DESTROY | count u8 (1–200) · count × { entity\_id u32 · reason u8 (0 DESPAWN, 1 KILLED → explosion, 2 COLLECTED) } | 6–1001 |
| PLAYER\_STATUS | slot u8 · state u8 (0 ALIVE, 1 DEAD, 2 RESPAWNING, 3 OUT) · lives u8 · score u32 | 7 |
| GAME\_EVENT | event u8 · param u32 | 5 |
| GAME\_OVER | result u8 (0 DEFEAT, 1 VICTORY, 2 ABORTED) · count u8 (1–4) · count × { slot u8 · score u32 } | 7–22 |

GAME\_EVENT values: 0 WAVE\_START (param = wave number) · 1 BOSS\_INCOMING (boss id) · 2 LEVEL\_CLEAR (next level id) · 3 PLAYER\_LEFT (slot).

**Destruction ordering.** Entities are only removed by ENTITY\_DESTROY, never by absence from a snapshot. Entity ids are never reused within a game, and the client remembers destroyed ids until GAME\_OVER. A late unreliable snapshot can therefore never resurrect an entity whose reliable destroy already arrived.

## 8. Error handling and security

The rule is simple: **a bad packet is dropped silently, never answered, never fatal.** No input from the network may crash a peer, allocate memory proportional to a value it claims, or read outside the received buffer.

**Validation pipeline.** Every received datagram goes through these checks in order; the first failure drops it. Failures of steps 1–4, 7, 8 and 9 increment the sender's malformed counter (if it has a session). A wrong state (step 6) does not: inputs still in flight after GAME\_OVER, or sent while the server waits for other players to load, are normal and must not get a client kicked.

1. **Size**: receive into a fixed 1500-byte buffer. Drop if fewer than 22 or more than 1200 bytes were received.
2. **Header constants**: `magic` = 0x5254, `version` = 1 (except the version-mismatch case in 7.1), unknown `flags` bits = 0, `reserved` = 0.
3. **Length**: `payload_size` = received bytes − 22, exactly.
4. **Opcode**: listed in section 6, and sent in the right direction (a server drops S→C opcodes).
5. **Session**: for non-handshake opcodes, `session_token` and source IP:port match one session. Handshake opcodes require `session_token` = 0.
6. **State**: the opcode is allowed in that session's current state. For reliable messages this is checked at delivery, see section 4.
7. **Payload bounds**: `payload_size` within the opcode's min–max from section 6.
8. **Parsing**: done with a bounds-checked reader (section 9). Counts are checked against their maximum *and* against the bytes actually left before any loop runs. Strings: length within limits, bytes printable. Enums and bools: in range. Size MUST match exactly what the fields describe; trailing bytes are malformed.
9. **Semantics**: the message makes sense in context (room exists, `part` < `part_count`, `input_seq` not absurdly ahead, and so on).

Only after step 9 does the packet count as received for acks (section 4), and only then does it refresh the timeout.

**Resource limits (server).**

| Resource | Limit |
| --- | --- |
| Sessions | 64 |
| Rooms | 16, 4 players each |
| Handshake packets per source IP | 10 per second (token bucket); excess dropped |
| Packets per session | 240 per second; above for 2 s → DISCONNECT KICKED\_FLOOD |
| Malformed packets per session | 50 in 10 s → DISCONNECT KICKED\_MALFORMED |
| Reliable queues | fixed sizes from section 4 |

All buffers and queues have fixed maximum sizes chosen at startup. A size field from the network is only used after it has been checked against these limits, so a forged `count = 255` or `payload_size = 65535` can never trigger an allocation or an out-of-bounds read.

**Anti-cheat by design.** Clients send only button states. The server decides movement, collisions, damage, scores and spawns, and clamps everything to game rules. A client can at worst send inputs a human could also press.

**Client-side robustness.** The client applies the same pipeline to server packets: unknown entity types, unknown event codes and unknown error codes are ignored or shown generically, and a snapshot can never create more than 576 entities per tick.

## 9. Examples and implementation notes

### 9.1 A full session

1. Handshake: CONNECT\_REQUEST → CONNECT\_CHALLENGE → CONNECT\_RESPONSE → CONNECT\_ACCEPT. Client is in LOBBY.
2. ROOM\_LIST\_REQUEST → ROOM\_LIST. Client sends ROOM\_JOIN(room 3) → ROOM\_STATE. Client is in ROOM.
3. PLAYER\_READY(1). Every member gets a new ROOM\_STATE. Once all are ready: GAME\_START → client loads the level → GAME\_LOADED.
4. In game: client sends PLAYER\_INPUT 60 times per second; server sends WORLD\_SNAPSHOT 30 times per second, plus reliable ENTITY\_DESTROY, PLAYER\_STATUS and GAME\_EVENT as things happen.
5. Boss dies: GAME\_OVER(VICTORY). Client is back in ROOM, not ready.
6. Client quits: DISCONNECT(QUIT) sent 3 times.

### 9.2 One packet, byte by byte

A PLAYER\_INPUT from a client with token `0x1A2B3C4D`, packet seq 261, acking the server's packet 64 and the 32 before it, carrying 2 inputs (UP + FIRE at input 513, UP at input 512). Total: 33 bytes.

```
52 54        magic "RT"
01           version 1
20           opcode PLAYER_INPUT
00 0B        payload_size 11
00           flags (unreliable)
00           reserved
1A 2B 3C 4D  session_token
01 05        seq 261
00 40        ack 64
FF FF FF FF  ack_bits: 32 previous packets received
00 00        rel_seq 0
-- payload --
02           count 2
00 00 02 01  input_seq 513
11           buttons UP | FIRE
00 00 02 00  input_seq 512
01           buttons UP
```

### 9.3 Bandwidth estimate

| Flow | Calculation | Rate |
| --- | --- | --- |
| Client → server inputs | 63 B × 60/s (8 inputs per packet) | ≈ 3.8 KB/s |
| Server → one client, 100 entities | (1186 B + 482 B, 2 parts) × 30/s | ≈ 50 KB/s |
| Server upload, full room of 4 | 4 × 50 KB/s | ≈ 200 KB/s |

This fits easily on home connections. If needed, a later version can add delta compression against the last acknowledged snapshot.

### 9.4 C++ implementation notes

- Put all protocol code (constants, opcodes, `Reader`, `Writer`, message structs, parse/serialize functions) in one shared library used by both client and server, so the two sides cannot drift apart.
- Use non-blocking sockets (e.g. Asio `udp::socket`) and one receive buffer of 1500 bytes; never size a buffer from a received field.
- Parse with a bounds-checked reader. Every read returns `false` instead of reading past the end:

```cpp
class Reader {
public:
    Reader(const std::uint8_t* data, std::size_t size) : _data(data), _size(size) {}

    bool u8(std::uint8_t& out) {
        if (!need(1)) return false;
        out = _data[_pos++];
        return true;
    }
    bool u16(std::uint16_t& out) {
        if (!need(2)) return false;
        out = static_cast<std::uint16_t>((_data[_pos] << 8) | _data[_pos + 1]);
        _pos += 2;
        return true;
    }
    bool u32(std::uint32_t& out) {
        if (!need(4)) return false;
        out = (std::uint32_t(_data[_pos]) << 24) | (std::uint32_t(_data[_pos + 1]) << 16)
            | (std::uint32_t(_data[_pos + 2]) << 8) | std::uint32_t(_data[_pos + 3]);
        _pos += 4;
        return true;
    }
    bool str(std::string& out, std::size_t maxLen) {
        std::uint8_t len;
        if (!u8(len) || len == 0 || len > maxLen || !need(len)) return false;
        for (std::size_t i = 0; i < len; ++i)
            if (_data[_pos + i] < 0x20 || _data[_pos + i] > 0x7E) return false;
        out.assign(reinterpret_cast<const char*>(_data + _pos), len);
        _pos += len;
        return true;
    }
    std::size_t remaining() const { return _size - _pos; }
    bool done() const { return _pos == _size; }

private:
    bool need(std::size_t n) const { return n <= _size - _pos; }
    const std::uint8_t* _data;
    std::size_t _size;
    std::size_t _pos = 0;
};

bool parseSnapshotHeader(Reader& r, SnapshotHeader& h) {
    std::uint16_t count;
    if (!r.u32(h.serverTick) || !r.u32(h.lastInputSeq) || !r.u8(h.part)
        || !r.u8(h.partCount) || !r.u16(count))
        return false;
    if (h.partCount == 0 || h.partCount > 8 || h.part >= h.partCount) return false;
    if (count > 72 || r.remaining() != count * 16u) return false;  // checked BEFORE looping
    h.entityCount = count;
    return true;
}
```

- Write a sequence comparison helper (`seqNewer(a, b)` from section 4) and use it everywhere; plain `<` breaks at wrap-around.
- Test the parser with random bytes and truncated real packets (a fuzzer such as libFuzzer, or a loop over random buffers): it must never crash, assert or allocate unboundedly.
- Simulate bad networks while testing (Linux `tc netem` with 5 % loss, 100 ms delay, reordering) to exercise the reliability layer.
