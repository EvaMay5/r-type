# Events

The **EventBus** (`R-engine/core/src/event_bus/EventBus.hpp`) lets one part of the code tell
others that something happened, without knowing who is listening.

For example, `CollisionSystem` doesn't know about life points. It only says "these two
entities touch". `LifeSystem` listens and removes life. The game listens for deaths and
kills the entity.

```mermaid
flowchart LR
    IM[InputManager] -- OnKeyPressed --> Client[Client]
    CS[CollisionSystem] -- CollisionEvent --> LS[LifeSystem]
    CS -- CollisionEvent --> Game[Game, server]
    LS -- DeathEvent --> Game
    SC[PlayerControlSystem] -- FireRequest --> Game
    AS[AnimationSystem] -- AnimationFinished --> Any[anyone]
    E[Engine] -- EngineStopping --> Client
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

## Game events (server)

| Event | Data | Sent by | When |
|---|---|---|---|
| `FireRequest` | `slot`, `muzzle` | `PlayerControlSystem` | A ship fires; `Game` spawns the shot |

> `OnKeyPressed` and `OnKeyReleased` hold a **reference** to the SFML event. It is only
> valid inside the callback: copy what you need, don't keep the event.

> The engine does **not** delete dead entities by itself. The game decides what to do
> with a `DeathEvent`. The server's `Game` collects them and kills each entity once at the
> start of the next tick (an entity hit twice in one tick gets two `DeathEvent`s), then
> sends ENTITY_DESTROY.
