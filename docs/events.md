# RFC: The Event Bus

```
R-Type Team                                                 Epitech Paris
Request for Comments: RTD-3                                  October 2026
Category: Informational

                          The R-Engine Event Bus
```

## Status of This Memo

This memo describes the event bus of R-Engine and lists the events the engine
publishes. Distribution of this memo is unlimited.

## Abstract

The event bus lets one part of the code tell others that something happened,
without knowing who is listening. It is how R-Engine keeps its systems
decoupled: the collision system does not know about life points, and the life
system does not know who handles deaths. This memo describes the interface,
its delivery semantics, and the catalog of engine events.

## Table of Contents

1. [Introduction](#1-introduction)
2. [Conventions and Terminology](#2-conventions-and-terminology)
3. [Interface](#3-interface)
4. [Delivery Semantics](#4-delivery-semantics)
5. [Engine Events](#5-engine-events)
6. [Security Considerations](#6-security-considerations)
7. [References](#7-references)

## 1. Introduction

The event bus is in `R-engine/core/src/event_bus/EventBus.hpp`. It implements
the Mediator pattern: publishers and subscribers only know the bus and the
event type.

Example: `CollisionSystem` only says "these two entities touch". `LifeSystem`
listens and removes life, then says "this entity died". The game listens for
deaths and destroys the entity.

```mermaid
flowchart LR
    IM[InputManager] -- OnKeyPressed --> Client[GameClient]
    CS[CollisionSystem] -- CollisionEvent --> LS[LifeSystem]
    LS -- DeathEvent --> Server[GameServer]
    AS[AnimationSystem] -- AnimationFinished --> Any[anyone]
    E[Engine] -- EngineStopping --> Main[client Main.cpp]
```

## 2. Conventions and Terminology

The key words "MUST", "MUST NOT", "SHOULD", "SHOULD NOT" and "MAY" are to be
interpreted as described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

| Term | Meaning |
|---|---|
| Event | Any struct. Its type is its identifier. |
| Publisher | Code that calls `publish(event)`. |
| Subscriber | A callback registered with `subscribe<Event>(callback)`. |

## 3. Interface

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

An event type does not need to be registered anywhere: any struct can be
published.

## 4. Delivery Semantics

1. Delivery is **synchronous**. `publish()` calls every listener of that type
   immediately; when `publish()` returns, all listeners have run. There is no
   queue.
2. Listeners are called in the order they subscribed.
3. A listener receives the event by `const` reference. It MUST NOT keep a
   reference or a pointer to the event after it returns.
4. Because delivery is synchronous, a listener runs inside the publisher's
   loop. A listener that kills entities SHOULD tolerate being called several
   times for the same entity in one tick.
5. Events are local to one program. They are never sent over the network.

## 5. Engine Events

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
  It is valid only inside the callback (Section 4, rule 3): copy what is
  needed.
- The engine does **not** delete dead entities by itself. The game decides
  what a `DeathEvent` does. In R-Type, `GameServer` destroys the entity (a
  second `DeathEvent` for the same entity in a tick is ignored), and clients
  remove it when it is missing from the next snapshot.

When an event is added, the table in Section 5 MUST be updated (see
[RTD-6](contributing.md)).

## 6. Security Considerations

The event bus is in-process and is not reachable from the network. Packets
received from the network are decoded by the game's network systems, which
then act on the world; they never publish raw network data as events.

## 7. References

- [RTD-1](architecture.md): Architecture.
- [RTD-2](ecs.md): The Entity Component System.
- [RTD-5, Section 9](how-to.md#9-react-to-a-key): Reacting to a key.
