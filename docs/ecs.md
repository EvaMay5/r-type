# ECS: entities, components, systems

The engine uses an **Entity Component System** (ECS):

- An **entity** is just a number (an ID). It has no data and no behaviour.
- A **component** is a small struct of data attached to an entity (a position, a sprite, a life count...).
- A **system** is a piece of logic that runs every frame on all entities that have some given components.

What an entity *is* comes only from its components. The player is "an entity with a
`Transform`, a `Sprite`, a `Velocity`, a `Controllable`, a `Life`, ...". A missile is
"an entity with a `Transform`, a `Sprite`, a `Velocity`, a `HitBox`, a `Damages`, ...".

## How it is stored

```
                 entity 0     entity 1     entity 2     entity 3
Transform   [ {10, 300} ][ {800,100} ][   empty   ][ {0, 0}    ]
Sprite      [ player    ][ enemy     ][   empty   ][ background]
Velocity    [ {0, 0}    ][ {-2, 0}   ]
Controllable[ {speed 2} ]
```

- **`Entity`** (`ecs/Entity.hpp`): wraps a `std::size_t`. It converts to `std::size_t`
  automatically, so you can use it as an index.
- **`SparseArray<Component>`** (`ecs/SparseArray.hpp`): one array per component type. Slot
  `i` holds the component of entity `i`, or is empty (`std::optional`). The array grows
  when needed.
- **`Registry`** (`ecs/Registry.hpp`): owns one `SparseArray` per component type and
  hands out entity IDs.

### Registry API

| Function | What it does |
|---|---|
| `registerComponent<T>()` | Creates the array for component `T`. Must be called once before using `T`. |
| `getComponents<T>()` | Returns the `SparseArray<T>`. |
| `spawnEntity()` | Returns a new entity. IDs of killed entities are reused (so never send them over the network: the server uses `NetworkIdentity::netId`). |
| `addComponent(e, T{...})` | Attaches a component to `e` (replaces it if it exists). |
| `emplaceComponent<T>(e, args...)` | Same, but builds the component in place. |
| `removeComponent<T>(e)` | Removes one component from `e`. |
| `killEntity(e)` | Removes all components of `e` and frees its ID. |
| `entityFromIndex(i)` | Turns an array index back into an `entity_t`. |

## Writing a system

Every system follows the same pattern: get the arrays it needs, loop over the indices,
skip entities that don't have all the components.

```cpp
void operator()(Engine &e) override
{
    auto &transforms = e.getRegistry().getComponents<Transform>();
    auto const &velocities = e.getRegistry().getComponents<Velocity>();

    for (std::size_t i = 0; i < transforms.size() && i < velocities.size(); ++i)
    {
        auto &transform = transforms[i];
        auto const &velocity = velocities[i];
        if (transform && velocity)          // entity i has both components
        {
            transform->position.x += velocity->x;
            transform->position.y += velocity->y;
        }
    }
}
```

## Engine components

**Core** components (`R-engine/core/src/components/`) are always registered. The others
come with their module (`R-engine/modules/<module>/src/components/`) and exist only if that
module was added.

| Component | From | Data | Used by |
|---|---|---|---|
| `Transform` | core | `position`, `rotation` (degrees), `scale` | Draw, Position, Collision |
| `Velocity` | core | `x`, `y` (pixels per tick) | Position |
| `HitBox` | core | `size`, `offset` (a circle is its bounding square) | Collision, Position |
| `Life` | core | `currentLife`, `maxLife` | Life |
| `Damages` | core | `amount` removed from what it touches | Life |
| `Heal` | core | `amount` added to what it touches | Life |
| `Team` | core | `id`; entities of the same team don't hurt each other | Life |
| `Invinsible` | core | none (tag): takes no damage | Life |
| `KeepInWindow` | core | none (tag): clamped inside the world | Position |
| `KillWhenOutOfWindow` | core | `margin`: `DeathEvent` once fully outside the world + margin | Position |
| `Sprite` | graphics | `texture`, optional `textureRect`, `zIndex`, `visible` | Draw, Animation, BackgroundScroll |
| `Animation` | graphics | an `AnimationSet` (named clips), the current clip and frame | Animation |
| `Controllable` | input | `speed` | Control |
| `ScrollingBackground` | graphics | `frameDuration` (ms between two 1-pixel steps) | BackgroundScroll |
| `NetworkIdentity` | core | `netId`, `type`: same id on the server and every client | game network systems |
| `Interpolation` | graphics | `from`, `to`, `duration` | Interpolation |

## Engine systems

| System | From | Stage | Needs | What it does |
|---|---|---|---|---|
| `PositionSystem` | core | Update | `Transform` + `Velocity` | Adds the velocity to the position, then applies `KeepInWindow` / `KillWhenOutOfWindow` with the world bounds (`EngineConfig::worldSize`). |
| `CollisionSystem` | core | Update | `HitBox` + `Transform` | Publishes a `CollisionEvent` for each pair of overlapping hitboxes. |
| `LifeSystem` | core | Update | `Life`, `Damages`, `Heal`, `Team`, `Invinsible` | On each `CollisionEvent` between different teams, applies damages/heals, then publishes `DeathEvent` when a life reaches 0. |
| `ControlSystem` | input | Update | `Controllable` + `Velocity` | Local keyboard control (offline games). |
| `BackgroundScrollSystem` | graphics | Render | `ScrollingBackground` + `Sprite` | Slides the `textureRect` 1 pixel every `frameDuration` ms. The texture must have `setRepeated(true)`. |
| `InterpolationSystem` | graphics | Render | `Transform` + `Interpolation` | Moves the position from `from` to `to` over `duration` seconds. |
| `AnimationSystem` | graphics | Render | `Animation` + `Sprite` | Picks the current frame and sets `textureRect`. Publishes `AnimationFinished` when a non-looping clip ends. |
| `DrawSystem` | graphics | Render | `Transform` + `Sprite` | Sends a draw command to the `GraphicsManager` for visible sprites. |

## Game components and systems

**Server** (`R-type/server/src/`, components registered by `Game`, systems by `Server`):

| Name | Kind | What it does |
|---|---|---|
| `PlayerShip` | component | `slot` of the player who owns the ship (also its colour in snapshots). |
| `PlayerInput` | component | Queued inputs, keys applied this tick, last input applied, speed, fire cooldown. |
| `Owner` | component | Slot of the player who fired a shot. |
| `Bounty` | component | Points, and the last player who hit it. |
| `NetworkReceiveSystem` | PreUpdate | Validates datagrams, delivers messages to the lobby and the game (inputs → `PlayerInput::queue`). |
| `PlayerControlSystem` | PreUpdate | Applies one queued input per tick: keys → velocity; holding FIRE publishes `FireRequest`. |
| `EnemySpawnSystem` | PostUpdate | Starts the next wave when due and spawns its enemies. |
| `SnapshotSystem` | PostUpdate | Sends WORLD_SNAPSHOT (every `NetworkIdentity`) to each player, at 30 Hz. |
| `NetworkSendSystem` | PostUpdate (last) | Session upkeep (timeouts, resends, acks), closes, sends. |

**Client** (`R-type/client/src/`, registered by `Client`):

| Name | Kind | What it does |
|---|---|---|
| `NetEntity` | component | Protocol flags of a mirrored entity (invulnerable...). |
| `PlayerShip` | component (tag) | Marks ships for the tilt animation. |
| `NetworkReceiveSystem` | PreUpdate | `ServerConnection` update, handles messages (lobby, snapshots, destroys...). |
| `InputSendSystem` | PreUpdate | Keys → PLAYER_INPUT, and predicts the local ship with it. |
| `RemoteInterpolationSystem` | PreUpdate | Moves, spawns and despawns the other entities on the render clock. |
| `ShipAnimationSystem` | Update | `tiltUp` / `tiltDown` / `idle` from the ship's last vertical move. |
| `BlinkSystem` | Update | Invulnerable entities blink. |
