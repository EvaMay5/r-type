# RFC: The Entity Component System

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-2                                  October 2026
Category: Informational

                    The R-Engine Entity Component System
```

## Status of This Memo

This memo describes the Entity Component System (ECS) of R-Engine and lists
the components and systems that exist today. Distribution of this memo is
unlimited.

## Abstract

R-Engine stores the game world as entities, components and systems. An entity
is only an identifier, a component is plain data attached to an entity, and a
system is logic that runs on every entity having a given set of components.
This memo describes how the data is stored, the `Registry` API, the rules a
system follows, and the catalog of engine and game components and systems.

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions and Terminology](#2-conventions-and-terminology)
3. [Storage Model](#3-storage-model)
4. [Registry Interface](#4-registry-interface)
5. [Writing a System](#5-writing-a-system)
6. [Engine Components](#6-engine-components)
7. [Engine Systems](#7-engine-systems)
8. [Game Components and Systems](#8-game-components-and-systems)
9. [Security Considerations](#9-security-considerations)
10. [References](#10-references)

## 1. Introduction

What an entity *is* comes only from its components. The player is "an entity
with a `Transform`, a `Sprite`, a `Velocity`, a `Life`, ...". A missile is "an
entity with a `Transform`, a `Velocity`, a `HitBox`, a `Damages`, ...". There
is no `Player` or `Missile` class: to change what an entity does, add or
remove components.

## 2. Conventions and Terminology

The key words "MUST", "MUST NOT", "SHOULD", "SHOULD NOT" and "MAY" are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

| Term | Meaning |
|---|---|
| Entity | A number (an ID). It has no data and no behavior. |
| Component | A small struct of data attached to an entity (a position, a sprite, a life count...). |
| System | Logic that runs every tick (or every frame) on all entities having some components. |
| Tag | A component with no data, used only to mark entities. |

## 3. Storage Model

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

## 4. Registry Interface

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

Rules:

1. A component type MUST be registered once before it is used.
2. Because entity IDs are reused, an entity ID MUST NOT be sent over the
   network. Replicated entities carry a `NetworkIdentity` whose `netId` is
   never reused (see [RTNP-3](protocol.md)).
3. Code MUST NOT keep an entity ID after the entity may have been killed.

## 5. Writing a System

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

Rules:

1. A system MUST check the bounds of every array it reads: arrays have
   different sizes.
2. A system SHOULD NOT kill entities while it loops over them. It SHOULD
   collect them first, or publish an event and let the owner destroy them.
3. Components MUST hold data only. The logic MUST go in systems.

## 6. Engine Components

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

## 7. Engine Systems

| System | From | Stage | Needs | What it does |
|---|---|---|---|---|
| `PositionSystem` | core | Update | `Transform` + `Velocity` | Adds the velocity to the position, then applies `KeepInWindow` / `KillWhenOutOfWindow` with the world bounds (`EngineConfig::worldSize`). |
| `CollisionSystem` | core | Update | `HitBox` + `Transform` | Publishes a `CollisionEvent` for each pair of overlapping hitboxes. |
| `LifeSystem` | core | Update | `Life`, `Damages`, `Heal`, `Team`, `Invinsible` | On each `CollisionEvent` between different teams, applies damages / heals, then publishes `DeathEvent` when a life reaches 0. |
| `ControlSystem` | input | Update | `Controllable` + `Velocity` | Local keyboard control (offline games). |
| `BackgroundScrollSystem` | graphics | Render | `ScrollingBackground` + `Sprite` | Slides the `textureRect` 1 pixel every `frameDuration` ms. The texture MUST have `setRepeated(true)`. |
| `InterpolationSystem` | graphics | Render | `Transform` + `Interpolation` | Moves the position from `from` to `to` over `duration` seconds. |
| `AnimationSystem` | graphics | Render | `Animation` + `Sprite` | Picks the current frame and sets `textureRect`. Publishes `AnimationFinished` when a non-looping clip ends. |
| `DrawSystem` | graphics | Render | `Transform` + `Sprite` | Sends a draw command to the `GraphicsManager` for visible sprites. |

## 8. Game Components and Systems

Server (`R-type/server/src/`) and client (`R-type/client/src/`) components
and systems are registered in each `Main.cpp` (the server's through
`registerServerSystems()`). Their network role is described in
[RTD-4](network.md).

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

When a component or a system is added, the matching table in this memo MUST be
updated (see [RTD-6](contributing.md)).

## 9. Security Considerations

The ECS is local to each program and is not exposed to the network. The only
link is `NetworkIdentity`: Section 4 requires that entity IDs, which are
reused, are never sent over the network, so a client cannot refer to a
server entity by guessing its index.

## 10. References

- [RTD-1](architecture.md): Architecture (stages and system order).
- [RTD-3](events.md): The Event Bus (`CollisionEvent`, `DeathEvent`).
- [RTD-5](how-to.md): Developer Procedures (adding components and systems).
