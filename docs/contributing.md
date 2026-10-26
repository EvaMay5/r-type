# Contributing

How we work as a team. These rules keep `main` working, the history readable,
and the documentation true.

## Branches

- `main` is the stable branch. Nobody pushes to it directly.
- Each feature or fix gets its own branch, created from an up-to-date `main`.
- Branch names start with a prefix:

  | Prefix | For | Example |
  |---|---|---|
  | `feat/` | a new feature | `feat/ClientSound`, `feat/DamageSystem` |
  | `fix/` | a bug fix | `fix/CollisionOffset` |

- Update your branch from `main` (merge or rebase) before opening the pull
  request.

## Commits

Keep commits small, one idea each. The message starts with a type:

| Type | For |
|---|---|
| `feat:` | new behavior |
| `fix:` | bug fix |
| `docs:` | documentation only |
| `refactor:` | code change with no new behavior |

Examples:

```
feat: add scrolling background system
fix: remove finished sounds without skipping elements
docs: add how-to for sound effects
```

## Pull requests

1. Before opening a pull request, check that the project builds
   (`cmake --build build`), that the tests pass (`cd build && ctest`), and
   that the game starts.
2. Target `main`, and describe what changed and how to test it.
3. At least one other team member reviews and approves it before it is
   merged.

Changes to `R-type/common/src/Protocol.cpp`, `R-engine/modules/network/src/`
or the server's `NetworkReceiveSystem` should come with tests for malformed
packets in `ProtocolTests`.

## Code style

- Engine code is in the `rengine` namespace, game code in `rtype`.
- One component or system per file, named after the class.
- Components are plain structs with data only. The logic goes in systems
  (see [ECS](ecs.md)).
- Headers use the Epitech header and `#ifndef NAME_HPP_` include guards.
- Naming:

  | Element | Style | Example |
  |---|---|---|
  | Classes and structs | `PascalCase` | `GameServer` |
  | Functions and variables | `camelCase` | `spawnEnemy` |
  | Private members | `_` prefix | `_clients` |
  | Constants | `UPPER_SNAKE_CASE` | `MAX_PLAYERS` |

## Documentation

A pull request that changes something described here updates the matching
page:

| When you add or change... | Update |
|---|---|
| a component or a system | the tables of [ECS](ecs.md) |
| an event | the table of [Events](events.md) |
| a module or the loop | [Architecture](architecture.md) |
| a network system | [Networking](network.md) |
| a packet, a field or a constant on the wire | the [protocol RFC](protocol.md), and bump `VERSION` if the wire format changes |
| something others will need to do again | a guide in [How-to](how-to.md) |

Only the protocol is written as an RFC. The other pages are normal docs.
