# Contributing

## Branches

- `main` is the stable branch. Nobody pushes to it directly.
- Create one branch per feature or fix, from an up-to-date `main`:

  | Prefix | For | Example |
  |---|---|---|
  | `feat/` | a new feature | `feat/ClientSound`, `feat/DamageSystem` |
  | `fix/` | a bug fix | `fix/CollisionOffset` |

## Commits

Small commits, one idea each, with a type prefix:

```
feat: add scrolling background system
fix: remove finished sounds without skipping elements
docs: add how-to for sound effects
```

| Type | For |
|---|---|
| `feat:` | new behaviour |
| `fix:` | bug fix |
| `docs:` | documentation only |
| `refactor:` | code change with no new behaviour |

## Pull requests

1. Make sure the project builds (`cmake --build --preset debug`) and the game starts.
2. Format the code with `./scripts/format.sh` (Windows: `.\scripts\format.ps1`) and commit
   the result. Enable the git hook once (`git config core.hooksPath scripts/git-hooks`): it
   refuses a push with unformatted code. See [Coding style](coding-style.md).
3. Open a pull request to `main` and describe what changed and how to test it.
4. At least one other team member reviews it before merging.

## Code style

The layout (indentation, braces, line length) is done by clang-format: see
[Coding style](coding-style.md). The other rules:

- Engine code goes in the `rengine` namespace, game code in `rtype`.
- One component or system per file; the file has the same name as the class.
- Components are plain structs with data only. The logic goes in systems.
- Headers use the Epitech header and `#ifndef NAME_HPP_` include guards.
- Classes and structs in `PascalCase`, functions and variables in `camelCase`,
  private members start with `_`.

## Documentation

When you add a component, a system, an event or a manager, update the matching table in
[ECS](ecs.md), [Events](events.md) or [Architecture](architecture.md). If it is something
other developers will need to do again, add a recipe to [How-to guides](how-to.md).
