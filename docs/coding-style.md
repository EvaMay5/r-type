# Coding style (clang-format)

The layout of the C++ code (indentation, braces, line length...) is not discussed in
reviews: **clang-format** applies it, and the CI refuses a pull request that is not
formatted. The naming rules are in [Contributing](contributing.md#code-style).

- [The one command to know](#the-one-command-to-know)
- [Check before each push (git hook)](#check-before-each-push-git-hook)
- [Why the exact version matters](#why-the-exact-version-matters)
- [What the CI checks](#what-the-ci-checks)
- [Use it in your editor](#use-it-in-your-editor)
- [The rules](#the-rules)
- [Troubleshooting](#troubleshooting)

---

## The one command to know

Before each commit, from anywhere in the repository:

| | Format the files | Only check (like the CI) |
|---|---|---|
| Linux / macOS | `./scripts/format.sh` | `./scripts/format.sh --check` |
| Windows | `.\scripts\format.ps1` | `.\scripts\format.ps1 -Check` |

Then look at the changes with `git diff` and commit them. `--check` prints nothing when
everything is fine.

The first run installs the right clang-format in `.tools/` (ignored by git), so it needs
Python 3:

- Ubuntu/Debian: `sudo apt install python3-venv` if the script asks for it;
- Windows: install Python from [python.org](https://www.python.org) and tick
  *Add python.exe to PATH*.

## Check before each push (git hook)

The GitHub CI cannot run on our organisation (GitHub Actions billing), so the check runs
**on your machine** instead, before each `git push`. Enable it **once per clone**, from the
root of the repository:

```sh
git config core.hooksPath scripts/git-hooks
```

It works the same on Linux and Windows (Git for Windows). From then on, every `git push`
runs the same check as the CI (`scripts/git-hooks/pre-push`):

- formatted: the push goes through (`pre-push: formatting OK.`);
- not formatted: the push is **refused**. Run `./scripts/format.sh`, commit, push again.

Notes:

- the hook checks the files **on disk**: format and **commit** before pushing, or you may
  push unformatted commits while the check passes (the hook warns you about it);
- to push anyway in an emergency: `git push --no-verify`. Then fix it in the next commit;
- to turn it off: `git config --unset core.hooksPath`.

## Why the exact version matters

The CI uses **clang-format 18.1.3** (the one in Ubuntu 24.04). Different versions do not
format the same way, **even between 18.x releases**. For example, for
`amount(amount) {};` 18.1.3 wants `){};` and 18.1.8 wants `) {};`: with two versions in
the team, nobody can make the CI pass.

So do **not** rely on the `clang-format` of your system:

- `sudo apt install clang-format-18` installs a command called `clang-format-18`, but
  `clang-format` alone stays your old version;
- even `clang-format-18` can be 18.1.8 on a recent Ubuntu.

The scripts install exactly 18.1.3, the same on every machine. If the CI version changes
one day (new Ubuntu image), update `VERSION` in `scripts/format.sh` and `scripts/format.ps1`.

### Install the right version by hand

If you prefer to use clang-format yourself (in a terminal, or from your editor) instead of
the scripts, install the exact CI version in a Python virtual environment. It does not touch
the clang-format of your system.

Linux / macOS:

```sh
python3 -m venv ~/cf18 && ~/cf18/bin/pip install clang-format==18.1.3
~/cf18/bin/clang-format --version     # must print 18.1.3
```

Windows (PowerShell):

```powershell
py -3 -m venv $HOME\cf18; & $HOME\cf18\Scripts\pip.exe install clang-format==18.1.3
& $HOME\cf18\Scripts\clang-format.exe --version     # must print 18.1.3
```

Then use that binary instead of `clang-format`, from the root of the repository:

```sh
# format every file
git ls-files '*.cpp' '*.hpp' | xargs ~/cf18/bin/clang-format -i
# check, like the CI (prints nothing when everything is fine)
git ls-files '*.cpp' '*.hpp' | xargs ~/cf18/bin/clang-format --dry-run --Werror
```

To type only `clang-format`, add an alias to your `~/.bashrc` or `~/.zshrc`:
`alias clang-format=~/cf18/bin/clang-format`. To remove it all: `rm -rf ~/cf18`.

## What the CI checks

> **Currently disabled** on GitHub: the jobs can't start because of the organisation's
> billing. The [git hook](#check-before-each-push-git-hook) runs the same check on your
> machine. The workflow file is kept so it can be enabled again later.

The `clang-format` job in `.github/workflows/ci.yml` runs on every pull request and every
push to `main`:

```sh
git ls-files '*.cpp' '*.hpp' | xargs clang-format --dry-run --Werror
```

That is the same as `./scripts/format.sh --check`. If it fails, open the job
(*Details* on the pull request): the log lists each file and line, with a `^` under the
place to fix. Run `./scripts/format.sh`, commit, push.

## Use it in your editor

Point your editor to the clang-format installed by the script (run the script once first),
and turn on *format on save*:

| Editor | Setting | Value |
|---|---|---|
| VS Code (C/C++ extension) | `C_Cpp.clang_format_path` | `${workspaceFolder}/.tools/clang-format-18.1.3/bin/clang-format` (Windows: `...\Scripts\clang-format.exe`) |
| Visual Studio | *Tools → Options → Text Editor → C/C++ → Code Style → Formatting*: tick *Use custom clang-format.exe file* | `.tools\clang-format-18.1.3\Scripts\clang-format.exe` |
| CLion | *Settings → Editor → Code Style*: *Enable ClangFormat* | CLion uses its own clang-format version: run the script before committing |

All of them read the `.clang-format` file at the root of the repository.

## The rules

The rules are in `.clang-format`. The main ones:

| Rule | Value |
|---|---|
| Base style | LLVM |
| Indentation | 4 spaces, no tabs |
| Line length | 100 columns |
| Braces | on their own line after a class, struct, enum, union or function; on the same line after `if`, `for`, `while`, `namespace` |
| Namespaces | content indented |
| Constructor initializers | after the `:`, one per line |
| Short functions on one line | only inside a class (`Inline`) |
| Short `if` / loops / blocks on one line | never |
| Pointers | `int *ptr` |
| Templates | `template <...>` always on its own line |
| Includes | not reordered |

Two things to know about `.clang-format`:

- an option name can depend on the version. `BreakTemplateDeclarations` only exists from
  clang-format 19, so we use the older name `AlwaysBreakTemplateDeclarations`. With an
  unknown option, clang-format refuses to run (`unknown key`);
- if you change a rule, run `./scripts/format.sh` and commit the result in the same pull
  request, or every other pull request will fail.

## Troubleshooting

| Problem | Cause | Fix |
|---|---|---|
| CI fails but `clang-format --dry-run` passes on your machine | Another clang-format version | Use `./scripts/format.sh`, or [install the right version by hand](#install-the-right-version-by-hand) |
| `unknown key '...'` | Option too recent for clang-format 18 | Use the name that works in 18 (see [The rules](#the-rules)) |
| Lines with `{};` keep failing | Versions disagree on it | Remove the `;` after a function body: `{}` |
| Every line of every file fails, mostly on Windows | CRLF line endings | `.gitattributes` forces LF; run `git add --renormalize .` once and commit |
| CI fails after merging `main` | Files that came with the merge are not formatted | Run `./scripts/format.sh` again after each merge |
| `ensurepip is not available` / venv error | `python3-venv` missing | `sudo apt install python3-venv` |
