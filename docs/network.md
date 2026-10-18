# Networking

The engine does the networking, so a game only **declares** things: its messages, which
components are replicated, how a client displays each kind of entity, and which keys
are actions. The wire format is specified in [Protocol](protocol.md).

## What is where

| Engine (`R-engine/src/network/`) | Game (`R-type/`) |
|---|---|
| UDP socket on its own I/O thread, bounded queues (`transport/`) | Port, server address, player name |
| Bounds-checked big-endian serialization (`serial/`) | The fields of its own messages |
| Header, acks, reliable ordered messages, ping/RTT, timeouts (`protocol/Connection`) | Which of its messages are reliable |
| Handshake, sessions, flood/malformed limits (`NetServer`, `NetClient`) | What to do when a player joins or leaves |
| Typed message registry, dispatch on the EventBus (`messages/`) | `PlayerJoined`, `PlayerLeft` |
| Entity replication: network ids, spawn/destroy/snapshots (`replication/`) | Replicated components, archetypes (`common/`, `client/src/game/Archetypes.cpp`) |
| Input sync: actions with redundancy, applied to the owner's entity | Key → action mapping, what Fire does |
| Interpolation of replicated positions on the client | — |

The rule we used to draw the line: *would an online Pong need exactly this code?* If yes,
it is in the engine.

## Layers

```mermaid
flowchart TB
    subgraph Game["R-Type"]
        Shared["common/Shared.cpp<br/>ids, messages, replicated components"]
        Rules["server: ServerGame, Weapon/Enemy systems"]
        Visuals["client: Archetypes (sprites, sounds)"]
    end
    subgraph Net["R-Engine network"]
        API["NetServer / NetClient<br/>sessions, handshake, limits, events"]
        Repl["ServerReplication / ClientReplication<br/>InterpolationSystem"]
        Msg["MessageRegistry"]
        Conn["Connection<br/>seq/ack, reliable channel, ping"]
        Serial["ByteWriter / ByteReader"]
        Sock["UdpSocket<br/>I/O thread (Asio)"]
    end
    Game --> API
    Game --> Msg
    Game --> Repl
    API --> Conn --> Serial
    API --> Sock
    Repl --> API
```

## Threads

The only network thread is the I/O thread inside `UdpSocket`. It runs the Asio event
loop, pushes received datagrams into a **bounded** queue (4096; extra ones are dropped),
and sends what the game thread gives it.

Everything else runs on the **game thread**: at the start of each tick the engine drains
the queue, validates the datagrams, runs the `Connection`s and publishes events. So the
`Registry` and the `EventBus` are never touched by two threads, and need no lock. The
game loop never waits for the network: a slow or dead client cannot freeze the server.

## When things happen in a tick

```mermaid
sequenceDiagram
    participant E as Engine::tick
    participant N as NetServer / NetClient
    participant G as Game (callback + systems)
    E->>N: beginTick: receive, validate, dispatch messages, publish events, apply inputs
    E->>G: update callback, then tick systems
    E->>E: flushDestroyed: EntityDestroyed events, entities removed
    E->>N: endTick: replication (spawn, destroy, snapshot), input send, resends, flush
```

Events (`PeerConnected`, `NetMessage<T>`...) are therefore always published at the start
of a tick, on the game thread, and handlers may freely create or destroy entities.

## Server

```cpp
rengine::Engine engine({.headless = true, .worldSize = {800, 450}, .gameId = MY_GAME_ID});
registerShared(engine);                       // same ids as the client
engine.getNetServer().listen(4242, 4);        // port, max players

bus.subscribe<rengine::PeerConnected>([&](rengine::PeerConnected const &e) {
    auto ship = r.spawnEntity();
    r.addComponent(ship, rengine::Replicated{SHIP});      // sent to every client
    r.addComponent(ship, rengine::NetOwner{e.peer});      // its inputs drive this entity
    r.addComponent(ship, rengine::ActionState{});         // ... through this component
    r.addComponent(ship, rengine::Controllable(3));       // ControlSystem moves it
    // Transform, Velocity, HitBox, Life...
});
bus.subscribe<rengine::PeerDisconnected>([&](rengine::PeerDisconnected const &e) {
    // e.reason == Timeout: the client crashed or lost its network
    server.broadcast(PlayerLeft{e.peer, e.name, e.reason});
});
engine.run();
```

- `headless = true`: no window, no audio, no drawing systems, no OpenGL context. The
  server needs no display.
- Every gameplay system reads `ActionState`, never the keyboard. `ActionState` is filled
  from the network for `NetOwner` entities and from the keyboard for `LocalPlayer`
  entities, so the same systems work for a local and a networked game.
- To destroy an entity, use `registry.markForDestroy(e)`. At the end of the tick the
  engine publishes `EntityDestroyed`, sends DESTROY to the clients, and removes it.

## Client

```cpp
rengine::Engine engine({.title = "My game", .worldSize = {800, 450}, .gameId = MY_GAME_ID});
registerShared(engine);
engine.getReplication().addArchetype(SHIP, [](rengine::Engine &e, rengine::entity_t ship) {
    e.getRegistry().addComponent(ship, rengine::Sprite(e.getResourceManager().getTexture("ship.png")));
});
engine.getInputManager().bind(sf::Keyboard::Key::Space, FIRE);  // arrows are bound by default
engine.getNetClient().connect("127.0.0.1", "4242", "Alice");
bus.subscribe<rengine::DisconnectedFromServer>([&](auto const &e) { engine.quit(); });
engine.run();
```

The client does not simulate replicated entities. When a SPAWN arrives, the engine
creates the entity, applies the replicated components, adds `NetworkId`, `NetOwner` and
`Interpolation`, then calls the archetype setup, which adds what is only for display.
Snapshots update the components; the `InterpolationSystem` moves the entity smoothly,
100 ms in the past (`EngineConfig::interpolationDelay`).

To find your own entity: the one whose `NetOwner::peer == engine.getNetClient().self()`.

## How-to: add a networked message

1. Write the struct in shared code, with one `serialize` function for both directions:

   ```cpp
   struct ScoreChanged {
       std::uint8_t slot = 0;
       std::uint32_t score = 0;
       template <class Ar> bool serialize(Ar &ar) { return ar(slot) && ar(score); }
   };
   ```

   `ar(x)` handles integers, `bool`, `float`, enums, `std::string`, `std::vector`,
   `std::array` and nested serializable structs. For bounded fields use
   `ar.string(name, 16)`, `ar.vector(list, 10)` and `ar.fixed16(value, scale)`.

2. Register it on both sides, with the same id (32 to 255):

   ```cpp
   engine.getMessages().add<ScoreChanged>(34, rengine::Reliability::Reliable);
   ```

3. Send and receive it:

   ```cpp
   server.broadcast(ScoreChanged{0, 1500});       // or server.send(peer, ...)
   client.send(ChatLine{"hi"});                   // client -> server

   bus.subscribe<rengine::NetMessage<ScoreChanged>>([](auto const &m) {
       // m.data.score; m.peer is the sender on the server, NO_PEER on the client
   });
   ```

A message that fails to decode is never published. On the server it counts as malformed.

## How-to: replicate a component

```cpp
struct Score {
    std::uint32_t value = 0;
    template <class Ar> bool serialize(Ar &ar) { return ar(value); }
};
engine.getRegistry().registerComponent<Score>();
engine.getReplication().addComponent<Score>(4);  // same id on both sides, 0-255
```

It must be default constructible. Engine components that cannot have a member function
get a free `netSerialize(Ar &, T &)` instead (see `replication/BuiltinSerializers.hpp`).
Every entity with `Replicated` sends all its registered components: keep them small
(a component is at most 255 bytes).

## Measuring

`NetServer::stats()` and `NetClient::stats()` give packets and bytes sent and received,
and resends. `rtt()` gives the round-trip time. On a local network, an R-Type client
receives about **10 KiB/s** with ten entities on screen.

To try a bad network on Linux:

```sh
sudo tc qdisc add dev lo root netem loss 5% delay 50ms reorder 10%
# play...
sudo tc qdisc del dev lo root
```

## Tests

```sh
cd build/debug && ctest --output-on-failure
```

| Test | What it covers |
|---|---|
| `SerialTests` | every type, big-endian, every truncation, bad bool/string/count, header checks, the protocol example, 200 000 random buffers |
| `ConnectionTests` | two `Connection`s over a simulated link with 30 % loss, duplicates and reordering: reliable messages arrive once and in order; RTT; timeouts |
| `NetworkTests` | real server and clients on loopback: handshake, replication, messages, wrong game, server full, 3000 garbage datagrams, a crashed client timing out |

## Next steps (Track 2)

- **Client-side prediction** of the local ship: snapshots already carry `last_input`, the
  last input the server applied, which is what reconciliation needs.
- **Delta snapshots**: send only components that changed since the last snapshot the
  client acknowledged.
- **Rooms**: several games per server, each with its own `Registry`.
- **Cookie handshake** and encryption (see [Protocol, section 8](protocol.md#8-security-notes)).
