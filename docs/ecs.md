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
| `spawnEntity()` | Returns a new entity. IDs of killed entities are reused. |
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

All in `R-engine/src/components/`, registered automatically by the engine.

| Component | Data | Used by |
|---|---|---|
| `Transform` | `position`, `rotation`, `scale` | Draw, Position, Collision |
| `Velocity` | `x`, `y` (pixels per frame) | Position, Control |
| `Sprite` | `texture`, optional `textureRect`, `zIndex` (lower = drawn first) | Draw, Animation, BackgroundScroll |
| `Animation` | an `AnimationSet` (named clips), the current clip and frame | Animation |
| `Controllable` | `speed` | Control |
| `HitBox` | a rectangle or a circle | Collision |
| `Life` | `currentLife`, `maxLife` | Life |
| `Damages` | `amount` removed from what it touches | Life |
| `Heal` | `amount` added to what it touches | Life |
| `Team` | `id`; entities of the same team don't hurt each other | Life |
| `ScrollingBackground` | `frameDuration` (ms between two 1-pixel steps) | BackgroundScroll |
| `KeepInWindow` | none (tag) | Position |
| `NetworkIdentity` | `netId`, `type`: same id on server and clients | game network systems |
| `Interpolation` | `from`, `to`, `duration` | Interpolation |

## Engine systems

All in `R-engine/src/systems/`, registered automatically, in this order.

| System | Needs | What it does |
|---|---|---|
| `ControlSystem` | `Controllable` + `Velocity` | Reads the arrow keys and sets the velocity to `direction × speed`. |
| `BackgroundScrollSystem` | `ScrollingBackground` + `Sprite` | Moves the sprite's `textureRect` 1 pixel to the right every `frameDuration` ms, and goes back to 0 at the end of the image. The texture must have `setRepeated(true)`. |
| `PositionSystem` | `Transform` + `Velocity` | Adds the velocity to the position. |
| `InterpolationSystem` | `Transform` + `Interpolation` | Moves the position from `from` to `to` over `duration` seconds. |
| `AnimationSystem` | `Animation` + `Sprite` | Picks the current frame from the clock and sets `textureRect`. Publishes `AnimationFinished` when a non-looping clip ends. |
| `CollisionSystem` | `HitBox` + `Transform` | Tests every pair of hitboxes and publishes a `CollisionEvent` for each overlap. |
| `LifeSystem` | `Life`, `Damages`, `Heal`, `Team` | On each `CollisionEvent` between different teams, applies damages/heals, then publishes `DeathEvent` when a life reaches 0. |
| `DrawSystem` | `Transform` + `Sprite` | Sends a draw command to the `GraphicsManager` (`Render` stage). |

## Game components and systems

Server (`R-type/server/src/`) and client (`R-type/client/src/`), registered in each
`Main.cpp`. See [Networking](network.md) for the network systems.

| Name | Side | Kind | What it does |
|---|---|---|---|
| `PlayerInput` | server | component | Last keys received for this ship, latched Shoot press, speed. |
| `PlayerControlSystem` | server | system | `PlayerInput` → `Velocity`, fires missiles. |
| `EnemySpawnSystem` | server | system | Spawns enemies on the right, destroys those off the left. |
| `PlayerShip` | client | component (tag) | Marks a player's ship. |
| `ShipAnimationSystem` | client | system | Plays `tiltUp`, `tiltDown` or `idle` depending on the ship's last vertical move. |
