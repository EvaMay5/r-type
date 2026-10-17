# Events

The **EventBus** (`R-engine/src/event_bus/EventBus.hpp`) lets one part of the code tell
others that something happened, without knowing who is listening.

For example, `CollisionSystem` doesn't know about life points. It only says "these two
entities touch". `LifeSystem` listens and removes life. The game listens for deaths and
kills the entity.

```mermaid
flowchart LR
    IM[InputManager] -- OnKeyPressed / OnKeyReleased --> Game[Main.cpp]
    CS[CollisionSystem] -- CollisionEvent --> LS[LifeSystem]
    LS -- DeathEvent --> Game
    AS[AnimationSystem] -- AnimationFinished --> Any[anyone]
```

## API

```cpp
// listen
engine.getEventBus().subscribe<rengine::DeathEvent>([&r](const rengine::DeathEvent &e) {
    r.killEntity(e.entity);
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
| `DeathEvent` | `entity` | `LifeSystem` | An entity's life reaches 0 |
| `AnimationFinished` | `entity`, `clip` | `AnimationSystem` | A non-looping clip has played its last frame |

> `OnKeyPressed` and `OnKeyReleased` hold a **reference** to the SFML event. It is only
> valid inside the callback: copy what you need, don't keep the event.

> The engine does **not** delete dead entities by itself. The game decides what to do
> with a `DeathEvent` (today `Main.cpp` calls `killEntity`).
