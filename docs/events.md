# Events

The event bus lets one part of the code tell others that something happened,
without knowing who is listening. It is in
`R-engine/core/src/event_bus/EventBus.hpp` and implements the Mediator
pattern: publishers and subscribers only know the bus and the event type.

Example: `CollisionSystem` only says "these two entities touch". `LifeSystem`
listens and removes life, then says "this entity died". The game listens for
deaths and destroys the entity. The collision system does not know about life
points, and the life system does not know who handles deaths.

```mermaid
flowchart LR
    IM[InputManager] -- OnKeyPressed --> Client[GameClient]
    CS[CollisionSystem] -- CollisionEvent --> LS[LifeSystem]
    LS -- DeathEvent --> Server[GameServer]
    AS[AnimationSystem] -- AnimationFinished --> Any[anyone]
    E[Engine] -- EngineStopping --> Main[client Main.cpp]
```

## Using it

```cpp
// listen
engine.getEventBus().subscribe<rengine::DeathEvent>([&r](const rengine::DeathEvent &e) {
    r.killEntity(e.entity);
});

// send
engine.getEventBus().publish(rengine::DeathEvent{.entity = someEntity});
```

| Function | What it does |
|---|---|
| `subscribe<Event>(callback)` | Adds a listener for one event type. |
| `publish(event)` | Calls every listener of that event type. |

An event is any struct; its type is its identifier. It does not need to be
registered anywhere.

## How events are delivered

- Delivery is **synchronous**. `publish()` calls every listener of that type
  immediately; when `publish()` returns, all listeners have run. There is no
  queue.
- Listeners are called in the order they subscribed.
- A listener receives the event by `const` reference. Don't keep a reference
  or a pointer to it after the listener returns.
- Because delivery is synchronous, a listener runs inside the publisher's
  loop. A listener that kills entities should handle being called several
  times for the same entity in one tick.
- Events are local to one program. They are never sent over the network.

## Engine events

| Event | Data | Sent by | When |
|---|---|---|---|
| `OnKeyPressed` | `event` (SFML `KeyPressed`) | `InputManager` | A key is pressed. |
| `OnKeyReleased` | `event` (SFML `KeyReleased`) | `InputManager` | A key is released. |
| `CollisionEvent` | `e1`, `e2` | `CollisionSystem` | Two hitboxes overlap (every tick while they overlap). |
| `DeathEvent` | `entity` | `LifeSystem` | An entity's life reaches 0. |
| `AnimationFinished` | `entity`, `clip` | `AnimationSystem` | A non-looping clip has played its last frame. |
| `EngineStopping` | none | `Engine` | `run()` left its loop; the modules (and the network) are still open. |

`OnKeyPressed` and `OnKeyReleased` exist only with the input module, and
`AnimationFinished` only with the graphics module.

Notes:

- `OnKeyPressed` and `OnKeyReleased` hold a **reference** to the SFML event.
  It is valid only inside the callback: copy what you need.
- The engine does **not** delete dead entities by itself. The game decides
  what a `DeathEvent` does. In R-Type, `GameServer` destroys the entity (a
  second `DeathEvent` for the same entity in a tick is ignored), and clients
  remove it when it is missing from the next snapshot.

When you add an event, add it to the table above.
