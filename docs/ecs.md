# ECS (Entity Component System)

R-Engine stores the game world as entities, components and systems.

| Term | Meaning |
|---|---|
| Entity | A number (an ID). It has no data and no behavior. |
| Component | A small struct of data attached to an entity (a position, a sprite, a life count...). |
| System | Logic that runs every tick (or every frame) on all entities having some components. |
| Tag | A component with no data, used only to mark entities. |

What an entity *is* comes only from its components. The player is "an entity
with a `Transform`, a `Sprite`, a `Velocity`, a `Life`, ...". A missile is "an
entity with a `Transform`, a `Velocity`, a `HitBox`, a `Damages`, ...". There
is no `Player` or `Missile` class: to change what an entity does, add or
remove components.

## How the data is stored

```
                 entity 0     entity 1     entity 2     entity 3
Transform   [ {10, 300} ][ {800,100} ][   empty   ][ {0, 0}    ]
Sprite      [ player    ][ enemy     ][   empty   ][ background]
Velocity    [ {0, 0}    ][ {-2, 0}   ]
HitBox      [ {34, 18}  ][ {36, 36}  ]
```

| Type | File | Role |
|---|---|---|
| `Entity` | `ecs/Entity.hpp` | Wraps a `std::size_t`. Converts to `std::size_t` automatically, so it can be used as an index. |
| `SparseArray<Component>` | `ecs/SparseArray.hpp` | One array per component type. Slot `i` holds the component of entity `i`, or is empty (`std::optional`). Grows when needed. |
| `Registry` | `ecs/Registry.hpp` | Owns one `SparseArray` per component type and hands out entity IDs. |

All three are in `R-engine/core/src/ecs/`.

## The registry

| Function | What it does |
|---|---|
| `registerComponent<T>()` | Creates the array for component `T`. |
| `getComponents<T>()` | Returns the `SparseArray<T>`. Throws `std::out_of_range` if `T` was never registered. |
| `spawnEntity()` | Returns a new entity. IDs of killed entities are reused. |
| `addComponent(e, T{...})` | Attaches a component to `e` (replaces it if it exists). |
| `emplaceComponent<T>(e, args...)` | Same, but builds the component in place. |
| `removeComponent<T>(e)` | Removes one component from `e`. |
| `killEntity(e)` | Removes all components of `e` and frees its ID. |
| `entityFromIndex(i)` | Turns an array index back into an `entity_t`. |

Things to keep in mind:

- A component type must be registered once before it is used.
- Entity IDs are reused, so never send one over the network. Replicated
  entities carry a `NetworkIdentity` whose `netId` is never reused (see the
  [protocol](protocol.md)).
- Don't keep an entity ID after the entity may have been killed.

## Writing a system

A system derives from `rengine::ISystem` and overrides `operator()`. Every
system follows the same pattern: get the arrays it needs, loop over the
indices, and skip the entities that do not have all the components.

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

- Check the bounds of every array you read: arrays have different sizes.
- Don't kill entities while looping over them. Collect them first, or publish
  an event and let the owner destroy them.
- Components hold data only. The logic goes in systems.

## Engine components

**Core** components (`R-engine/core/src/components/`) are always registered.
The others come with their module
(`R-engine/modules/<module>/src/components/`) and exist only if that module
was added.

| Component | From | Data | Used by |
|---|---|---|---|
| `Transform` | core | `position`, `rotation` (degrees), `scale` | Draw, Position, Collision |
| `Velocity` | core | `x`, `y` (pixels per tick) | Position |
| `HitBox` | core | `size`, `offset` (a circle is its bounding square) | Collision, Position |
| `Life` | core | `currentLife`, `maxLife` | Life |
| `Damages` | core | `amount` removed from what it touches | Life |
| `Heal` | core | `amount` added to what it touches | Life |
| `Team` | core | `id`; entities of the same team do not hurt each other | Life |
| `Invinsible` | core | none (tag): takes no damage | Life |
| `KeepInWindow` | core | none (tag): clamped inside the world | Position |
| `KillWhenOutOfWindow` | core | `margin`: `DeathEvent` once fully outside the world + margin | Position |
| `NetworkIdentity` | core | `netId`, `type`: same id on the server and every client | game network systems |
| `Sprite` | graphics | `texture`, optional `textureRect`, `zIndex`, `visible` | Draw, Animation, BackgroundScroll |
| `Animation` | graphics | an `AnimationSet` (named clips), the current clip and frame | Animation |
| `ScrollingBackground` | graphics | `frameDuration` (ms between two 1-pixel steps) | BackgroundScroll |
| `Interpolation` | graphics | `from`, `to`, `duration` | Interpolation |
| `Controllable` | input | `speed` | Control |

## Engine systems

| System | From | Stage | Needs | What it does |
|---|---|---|---|---|
| `PositionSystem` | core | Update | `Transform` + `Velocity` | Adds the velocity to the position, then applies `KeepInWindow` / `KillWhenOutOfWindow` with the world bounds (`EngineConfig::worldSize`). |
| `CollisionSystem` | core | Update | `HitBox` + `Transform` | Publishes a `CollisionEvent` for each pair of overlapping hitboxes. |
| `LifeSystem` | core | Update | `Life`, `Damages`, `Heal`, `Team`, `Invinsible` | On each `CollisionEvent` between different teams, applies damages / heals, then publishes `DeathEvent` when a life reaches 0. |
| `ControlSystem` | input | Update | `Controllable` + `Velocity` | Local keyboard control (offline games). |
| `BackgroundScrollSystem` | graphics | Render | `ScrollingBackground` + `Sprite` | Slides the `textureRect` 1 pixel every `frameDuration` ms. The texture needs `setRepeated(true)`. |
| `InterpolationSystem` | graphics | Render | `Transform` + `Interpolation` | Moves the position from `from` to `to` over `duration` seconds. |
| `AnimationSystem` | graphics | Render | `Animation` + `Sprite` | Picks the current frame and sets `textureRect`. Publishes `AnimationFinished` when a non-looping clip ends. |
| `DrawSystem` | graphics | Render | `Transform` + `Sprite` | Sends a draw command to the `GraphicsManager` for visible sprites. |

## Game components and systems

Server (`R-type/server/src/`) and client (`R-type/client/src/`) components
and systems are registered in each `Main.cpp` (the server's through
`registerServerSystems()`). Their network role is described in
[Networking](network.md).

| Name | Side | Kind | What it does |
|---|---|---|---|
| `PlayerInput` | server | component | Queued inputs, last keys applied, latched Shoot press, speed. |
| `NetworkReceiveSystem` | server | PreUpdate | Connections, disconnections, timeouts, lobby requests; queues each client's inputs in its ship's `PlayerInput`. |
| `PlayerControlSystem` | server | PreUpdate | Applies one queued input per tick: `PlayerInput` → `Velocity`, fires a missile on a Shoot press. |
| `EnemySpawnSystem` | server | PostUpdate | During a game, spawns enemies on the right and destroys those off the left. |
| `SnapshotSystem` | server | PostUpdate | Sends every `NetworkIdentity` + `Transform` to each in-game client, with the last input applied for it. |
| `LobbySystem` | server | PostUpdate | Room states every 500 ms, game over when every ship is destroyed. |
| `PlayerShip` | client | component (tag) | Marks a player's ship. |
| `InputSendSystem` | client | PreUpdate | `Connect` until welcomed, then the keys 60 times per second, and predicts the local ship. |
| `NetworkReceiveSystem` | client | PreUpdate | Welcome, lobby packets, snapshots; reconnects after 5 s of silence. |
| `RemoteInterpolationSystem` | client | PreUpdate | Spawns, moves and destroys the other entities on the render clock. |
| `LobbySystem` | client | PreUpdate | Repeats room requests (list, join / create, ready) every 500 ms; window title. |
| `ShipAnimationSystem` | client | Update | Plays `tiltUp`, `tiltDown` or `idle` depending on the ship's last vertical move. |

When you add a component or a system, add it to the matching table on this
page.
