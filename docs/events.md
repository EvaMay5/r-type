# Events

The **EventBus** (`R-engine/src/event_bus/EventBus.hpp`) lets one part of the code tell
others that something happened, without knowing who is listening.

For example, `CollisionSystem` doesn't know about life points. It only says "these two
entities touch". `LifeSystem` listens and removes life. The game listens for deaths and
destroys the entity.

```mermaid
flowchart LR
    IM[InputManager] -- OnKeyPressed / OnKeyReleased --> Game[Main.cpp]
    CS[CollisionSystem] -- CollisionEvent --> LS[LifeSystem]
    LS -- DeathEvent --> Game
    AS[AnimationSystem] -- AnimationFinished --> Any[anyone]
    NS[NetServer] -- PeerConnected / PeerDisconnected / NetMessage --> Game
    NC[NetClient] -- ConnectedToServer / DisconnectedFromServer / NetMessage --> Game
    E[Engine] -- EntityDestroyed --> Repl[ServerReplication]
```

## API

```cpp
// listen
engine.getEventBus().subscribe<rengine::DeathEvent>([&r](const rengine::DeathEvent &e) {
    r.markForDestroy(e.entity);
});

// send
engine.getEventBus().publish(rengine::DeathEvent{.entity = someEntity});
```

- `subscribe<Event>(callback)` adds a listener for one event type.
- `publish(event)` calls every listener of that type **immediately**, in the order they
  subscribed. There is no queue: when `publish` returns, all listeners have run.
- An event can be any struct. You don't need to register it anywhere.

## Engine events

| Event | Data | Sent by | When |
|---|---|---|---|
| `OnKeyPressed` | `event` (SFML `KeyPressed`) | `InputManager` | A key is pressed |
| `OnKeyReleased` | `event` (SFML `KeyReleased`) | `InputManager` | A key is released |
| `CollisionEvent` | `e1`, `e2` | `CollisionSystem` | Two hitboxes overlap (every frame while they overlap) |
| `DeathEvent` | `entity` | `LifeSystem` | An entity's life reaches 0 (once) |
| `AnimationFinished` | `entity`, `clip` | `AnimationSystem` | A non-looping clip has played its last frame |
| `EntityDestroyed` | `entity` | `Engine` | End of tick, just before a `markForDestroy` entity is removed (its components are still there) |
| `PeerConnected` | `peer`, `name` | `NetServer` | A client finished the handshake |
| `PeerDisconnected` | `peer`, `name`, `reason` | `NetServer` | A client left, was kicked, or timed out (`reason == Timeout`: it crashed) |
| `ConnectedToServer` | `self` | `NetClient` | The handshake succeeded |
| `DisconnectedFromServer` | `reason` | `NetClient` | The connection failed or ended |
| `NetMessage<T>` | `peer`, `data` | `NetServer`, `NetClient` | A game message `T` was received (see [Networking](network.md)) |

Network events are published at the start of a tick, on the game thread.

> `OnKeyPressed` and `OnKeyReleased` hold a **reference** to the SFML event. It is only
> valid inside the callback: copy what you need, don't keep the event.

> The engine does **not** delete dead entities by itself. The game decides what to do
> with a `DeathEvent` (the R-Type server calls `markForDestroy` and schedules a respawn).
