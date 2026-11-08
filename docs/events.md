# Events

The **EventBus** (`R-engine/core/src/event_bus/EventBus.hpp`) lets one part of the code tell
others that something happened, without knowing who is listening.

For example, `CollisionSystem` doesn't know about life points. It only says "these two
entities touch". `LifeSystem` listens and removes life. The game listens for deaths and
kills the entity.

```mermaid
flowchart LR
    IM[InputManager] -- OnKeyPressed --> Client[GameClient]
    CS[CollisionSystem] -- CollisionEvent --> LS[LifeSystem]
    LS -- DeathEvent --> Server[World]
    AS[AnimationSystem] -- AnimationFinished --> Any[anyone]
    E[Engine] -- EngineStopping --> Main[client Main.cpp]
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
| `EngineStopping` | none | `Engine` | `run()` left its loop; the network is still open |

`OnKeyPressed` / `OnKeyReleased` come with the input module, `AnimationFinished` with the graphics module.

> `OnKeyPressed` and `OnKeyReleased` hold a **reference** to the SFML event. It is only
> valid inside the callback: copy what you need, don't keep the event.

> The engine does **not** delete dead entities by itself. The game decides what to do
> with a `DeathEvent`. On the server, the room's `World` destroys the entity (a second
> `DeathEvent` for the same entity in a tick is ignored); clients remove it when it is
> missing from the next snapshot.
