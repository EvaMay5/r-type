# ECS: entities, components, systems

The engine uses an **Entity Component System** (ECS):

- An **entity** is just a number (an ID). It has no data and no behaviour.
- A **component** is a small struct of data attached to an entity (a position, a sprite, a life count...).
- A **system** is a piece of logic that runs every tick (or every frame) on all entities that have some given components.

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
| `spawnEntity()` | Returns a new entity. IDs of killed entities are reused. |
| `isAlive(e)` | Whether `e` is a live entity. |
| `addComponent(e, T{...})` | Attaches a component to `e` (replaces it if it exists). |
| `emplaceComponent<T>(e, args...)` | Same, but builds the component in place. |
| `removeComponent<T>(e)` | Removes one component from `e`. |
| `markForDestroy(e)` | **The usual way to destroy.** The engine publishes `EntityDestroyed`, then kills `e`, at the end of the tick. Safe to call several times and from any system or event handler. |
| `killEntity(e)` | Removes all components of `e` right away and frees its ID. Does nothing on a dead entity. |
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

All in `R-engine/src/components/` (network ones in `R-engine/src/network/replication/NetComponents.hpp`),
registered automatically by the engine.

| Component | Data | Used by |
|---|---|---|
| `Transform` | `position`, `rotation`, `scale` | Draw, Position, Collision |
| `Velocity` | `x`, `y` (pixels per tick) | Position, Control |
| `Sprite` | `texture`, optional `textureRect`, `zIndex` (lower = drawn first) | Draw, Animation, BackgroundScroll |
| `Animation` | an `AnimationSet` (named clips), the current clip and frame | Animation |
| `ActionState` | `bits` (actions held this tick), `previous` | Control, game systems |
| `LocalPlayer` | none (tag): `ActionState` comes from this machine's keyboard | LocalInput |
| `Controllable` | `speed` | Control |
| `HitBox` | `size`, `offset` from the position | Collision, Position |
| `Life` | `currentLife`, `maxLife` | Life |
| `Damages` | `amount` removed from what it touches | Life |
| `Heal` | `amount` added to what it touches | Life |
| `Team` | `id`; entities of the same team don't hurt each other | Life |
| `Invincible` | none (tag): takes no damage | Life |
| `DestroyOnCollision` | none (tag): destroyed when it hits another team (missiles) | Life |
| `KeepInWindow` | none (tag): stays inside the world | Position |
| `KillWhenOutOfWindow` | `margin`: destroyed once fully outside the world by more than that | Position |
| `ScrollingBackground` | `frameDuration` (ms between two 1-pixel steps) | BackgroundScroll |
| `Replicated` | `archetype`: sent to the clients (server side) | Replication |
| `NetworkId` | `id` on the network, set by the engine | Replication |
| `NetOwner` | `peer` that controls the entity | Input sync, Replication |
| `Interpolation` | received positions (client side, set by the engine) | Interpolation |

## Engine systems

All in `R-engine/src/systems/` (and `network/replication/InterpolationSystem.hpp`),
registered automatically. See [Architecture](architecture.md#system-order) for the order.

| System | Stage | Needs | What it does |
|---|---|---|---|
| `LocalInputSystem` | tick | `LocalPlayer` + `ActionState` | Copies the keyboard actions (`InputManager::getActions`) into `ActionState`. |
| `ControlSystem` | tick | `Controllable` + `ActionState` + `Velocity` | Sets the velocity to `direction × speed` from the Up/Down/Left/Right actions. |
| `PositionSystem` | tick | `Transform` + `Velocity` | Adds the velocity to the position, then applies `KeepInWindow` and `KillWhenOutOfWindow`. Skips `Interpolation` entities. |
| `CollisionSystem` | tick | `HitBox` + `Transform` | Tests every pair of hitboxes and publishes a `CollisionEvent` for each overlap. |
| `LifeSystem` | tick | `Life`, `Damages`, `Heal`, `Team` | On each `CollisionEvent` between different teams, applies damages/heals, publishes `DeathEvent` once when a life reaches 0, destroys `DestroyOnCollision` entities. |
| `BackgroundScrollSystem` | frame | `ScrollingBackground` + `Sprite` | Moves the sprite's `textureRect` 1 pixel to the right every `frameDuration` ms. The texture must have `setRepeated(true)`. |
| `InterpolationSystem` | frame | `Interpolation` + `Transform` | Places replicated entities between two snapshots (client). |
| `AnimationSystem` | frame | `Animation` + `Sprite` | Picks the current frame from the clock and sets `textureRect`. Publishes `AnimationFinished` when a non-looping clip ends. |
| `DrawSystem` | frame | `Transform` + `Sprite` | Sends a draw command to the `GraphicsManager`. |

## Game components and systems

| Name | Where | Kind | What it does |
|---|---|---|---|
| `PlayerSlot` | `R-type/common/` | component, replicated | Player number 0-3, gives the ship its color. |
| `Weapon` | `R-type/server/` | component | Fire cooldown of a ship. |
| `EnemyGun` | `R-type/server/` | component | When an enemy shoots next. |
| `WeaponSystem` | `R-type/server/` | system | Spawns a missile while Fire is held. |
| `EnemySystem` | `R-type/server/` | system | Spawns Bydos on the right at random heights, makes them shoot. |
| `PlayerShip` | `R-type/client/` | component (tag) | Marks ships for the tilt animation. |
| `ShipAnimationSystem` | `R-type/client/` | system | Plays `tiltUp`, `tiltDown` or `idle` from the ship's vertical velocity. |
