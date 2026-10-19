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
| `style:` | formatting only, no code change |

## Pull requests

1. Make sure the project builds (`cmake --build build`) and the game starts.
2. Make sure the code is formatted (`cmake --build --preset debug --target format-check`).
3. Open a pull request to `main` and describe what changed and how to test it.
4. At least one other team member reviews it before merging.

## Code style

- Engine code goes in the `rengine` namespace, game code in `rtype`.
- One component or system per file; the file has the same name as the class.
- Components are plain structs with data only. The logic goes in systems.
- Headers use the Epitech header and `#ifndef NAME_HPP_` include guards.
- Classes and structs in `PascalCase`, functions and variables in `camelCase`,
  private members start with `_`.

## Formatting

The code is formatted with `clang-format`. The rules are in the `.clang-format` file at the
root of the repository: 4-space indentation, 80 columns, braces on a new line for functions
and classes, on the same line for `if` / `for` / `while`.

Format the whole project:

```bash
cmake --build --preset debug --target format
```

Check the formatting without changing anything (fails if a file is not formatted):

```bash
cmake --build --preset debug --target format-check
```

If `build/debug` does not exist yet, run `cmake --preset debug` first.

You can also call `clang-format` directly:

```bash
clang-format -i R-engine/src/Engine.cpp                  # one file
git ls-files -z '*.cpp' '*.hpp' | xargs -0 clang-format -i  # every file
```

Without `-i`, `clang-format` prints the result instead of changing the file.

!!! warning
    `clang-format` looks for `.clang-format` in the file's folder, then in its parent folders.
    If it does not find one, it silently uses the default LLVM style (2-space indentation).
    Always run it from inside the repository, and do not delete `.clang-format`.

To format on save, install the C/C++ or clangd extension in VS Code and enable
*Editor: Format On Save*. The editor uses `.clang-format` automatically.

Put formatting-only changes in their own `style:` commit so reviews stay readable.

## Documentation

When you add a component, a system, an event or a manager, update the matching table in
[ECS](ecs.md), [Events](events.md) or [Architecture](architecture.md). If it is something
other developers will need to do again, add a recipe to [How-to guides](how-to.md).
