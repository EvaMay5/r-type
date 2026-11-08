<div align="center">

# R-Type

**A networked, multiplayer horizontal shoot'em up, built on our own C++ game engine: R-Engine.**

[![CI](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2/actions/workflows/ci.yml/badge.svg)](https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.25%2B-064F8C?logo=cmake&logoColor=white)
![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows-lightgrey)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

[Features](#features) •
[Supported platforms](#supported-platforms) •
[Quick start](#quick-start) •
[Controls](#controls) •
[Documentation](#documentation) •
[License](#license)

</div>

---

## About

R-Type is a remake of the classic horizontal shoot'em up. Up to **4 players** fight
waves of enemies together over the network.

The game is **client/server**: the **server** runs the whole simulation, the **client**
sends the player's inputs and renders what the server sends back. They talk over UDP with
our own binary protocol, specified in the [protocol RFC](docs/protocol.md).

| Folder | What it is |
|---|---|
| [`R-engine/`](R-engine) | Our game engine: a core (ECS, events, fixed-tick loop) plus optional modules: network, resources, graphics, input, audio, scene, scripting. |
| [`R-type/`](R-type) | The game: `server/`, `client/` and `common/` (the protocol, shared by both). |
| [`Block-break/`](Block-break) | A second, local game on the same engine: a brick breaker ([docs](docs/block-break.md)). |
| [`assets/`](assets) | Images, sounds, scenes, prefabs and Lua scripts. |
| [`docs/`](docs/index.md) | Developer documentation. |

> [!NOTE]
> **Status: work in progress.** A main menu listing the rooms, up to 8 rooms playing at the
> same time with up to 4 players each, enemy waves, a boss, scrolling background and music.

## Features

- **Authoritative server** at a fixed 60 ticks per second, headless (no SFML needed).
- **Client-side prediction** for your own ship and **interpolation** for everything else,
  so the game stays smooth with lag.
- **Custom UDP protocol**, little-endian, bounds-checked, documented as an
  [RFC](docs/protocol.md).
- **Lobby**: rooms, ready check, automatic return to the lobby on game over.
- **Data-driven scenes**: levels, waves and prefabs are JSON files; enemy behaviour is
  scripted in **Lua**.
- **Modular engine**: an ECS core with no dependency, and optional modules you only link
  when you need them.

## Supported platforms

| Platform | Compiler | Status |
|---|---|---|
| **Linux** (tested on Ubuntu 24.04) | GCC or Clang with C++20 support | ✅ Supported and tested |
| **Windows** | MSVC (Visual Studio 2022) | ✅ Supported and tested, see [Building on Windows](docs/windows.md) |
| macOS | Apple Clang | ⚠️ Not tested |

The client and the server of different platforms can play together: the protocol does not
depend on the host's endianness or on struct padding.

## Requirements

| Tool | Version |
|---|---|
| C++ compiler | C++20 (GCC, Clang or MSVC) |
| [CMake](https://cmake.org/) | 3.25 or newer |
| [Ninja](https://ninja-build.org/) | any recent version (`sudo apt install ninja-build`) |
| [vcpkg](https://vcpkg.io/) | any recent version, with `VCPKG_ROOT` set |

Libraries are installed automatically by vcpkg (see [`vcpkg.json`](vcpkg.json)):

| Library | Used for | Needed by |
|---|---|---|
| [SFML 3](https://www.sfml-dev.org/) | window, graphics, audio | client only |
| [Asio](https://think-async.com/Asio/) (standalone, no Boost) | networking | client and server |
| [Lua](https://www.lua.org/) + [sol2](https://github.com/ThePhD/sol2) | scripting | client and server |
| [nlohmann/json](https://github.com/nlohmann/json) | scene and prefab files | client and server |

## Quick start

### Linux

```sh
export VCPKG_ROOT=/path/to/vcpkg      # once, if not already set
cmake -B build --preset release       # or --preset debug
cmake --build build
```

This creates `build/R-type/r-type_server` and `build/R-type/r-type_client`, plus
`build/Block-break/block_break`, our second game (see [Block Break](docs/block-break.md)).

> [!TIP]
> **Server only** (for example on a machine without a screen): add
> `-DRTYPE_BUILD_CLIENT=OFF`. The server does not use SFML at all, and vcpkg will not
> install it.

### Windows

Install **Visual Studio 2022** (with *Desktop development with C++*) and **Git**, then
double-click `scripts\windows-build.bat` (or run `.\scripts\windows-build.ps1`). It sets
up vcpkg and builds `build\windows-release\R-type\r-type_server.exe` and
`r-type_client.exe`. Details and troubleshooting: [Building on Windows](docs/windows.md).

### Run

Start the server, then one client per player (up to 4), **from the root of the
repository** so the `assets/` folder is found:

```sh
./build/R-type/r-type_server [port]          # default port 4242
./build/R-type/r-type_client [host] [port]   # default 127.0.0.1 4242
```

To play with **other computers**, give the client the IP address of the server computer
instead of `127.0.0.1`. If it stays on "connecting...", see
[Playing over a network](docs/network-play.md).

The first client creates the room, the next ones join it. Each player presses **Enter**
when ready; the game starts when everybody is ready, and goes back to the room when every
ship is destroyed. The window title shows the room and who is ready.

## Controls

| Key | Action |
|---|---|
| <kbd>Enter</kbd> | Ready / not ready (in the room) |
| <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> | Move the ship |
| <kbd>Space</kbd> | Shoot (one missile per press) |
| <kbd>F10</kbd> | Colorblind filter: none → protanopia → deuteranopia → tritanopia |
| <kbd>Esc</kbd> or close the window | Quit |

## Project layout

```text
.
├── R-engine/
│   ├── core/src/       r-engine-core: Engine, IModule (no dependency)
│   │   ├── ecs/        Entity, SparseArray, Registry
│   │   ├── math/       Vector2f, FloatRect
│   │   ├── components/ Transform, Velocity, HitBox, Life, ...
│   │   ├── systems/    Position, Collision, Life
│   │   └── event_bus/  EventBus and core events
│   └── modules/        Optional modules, one library each
│       ├── network/    NetworkManager (UDP, Asio), Serializer
│       ├── resources/  ResourceManager (SFML)
│       ├── graphics/   GraphicsManager, Sprite, Animation, Interpolation, Draw systems (SFML)
│       ├── input/      InputManager, ControlSystem (SFML)
│       ├── audio/      SoundManager (SFML)
│       ├── scene/      SceneManager, JSON scenes and prefabs
│       └── scripting/  Lua scripts (sol2)
├── R-type/
│   ├── common/src/     Protocol (packets) and Movement, shared by server and client
│   ├── server/src/     GameServer, Lobby, server components and systems
│   └── client/src/     GameClient, client components and systems
├── assets/             Images, sounds, scenes, prefabs, Lua scripts
├── docs/               Developer documentation
├── scripts/            Format and Windows build scripts
├── CMakeLists.txt
├── CMakePresets.json
└── vcpkg.json
```

## Documentation

The developer documentation is in [`docs/`](docs/index.md):

| Page | Contents |
|---|---|
| [Architecture](docs/architecture.md) | How the engine is organised and how a frame runs |
| [ECS](docs/ecs.md) | Entities, components and systems |
| [Events](docs/events.md) | The event bus and the events it carries |
| [Scenes](docs/scenes.md) | JSON scenes, prefabs and scene behaviours |
| [Scripting](docs/scripting.md) | Lua scripts |
| [Networking](docs/network.md) | Lobby, lag compensation, tick order |
| [**Protocol specification**](docs/protocol.md) | The RTNP wire protocol, in RFC format: types, packets, error handling |
| [Block Break](docs/block-break.md) | The second game: a local brick breaker on the same engine |
| [How-to guides](docs/how-to.md) | Step-by-step tutorials (new component, new system, sounds, ...) |
| [Contributing](docs/contributing.md) | Branches, commits and pull requests |
| [Coding style](docs/coding-style.md) | clang-format: run `./scripts/format.sh` before each commit |
| [Building on Windows](docs/windows.md) | The Windows build script and troubleshooting |

<details>
<summary><b>Browse the docs as a website (MkDocs)</b></summary>

Install MkDocs and the `pymdown-extensions` plugin (needed for the diagrams). Pick
**one** of these:

```sh
# Ubuntu / Debian
sudo apt install mkdocs python3-pymdownx

# Any Linux, macOS or Windows (with pipx)
pipx install mkdocs
pipx inject mkdocs pymdown-extensions
```

Then, from the root of the repository:

```sh
mkdocs serve        # then open http://127.0.0.1:8000
```

On recent Ubuntu/Debian, `pip install` fails with an `externally-managed-environment`
error. Use `apt` or `pipx` as shown above.

</details>

## License

This project is released under the [MIT License](LICENSE).

## Authors

Epitech PGE3 2026 — R-Type team.

| Name | Contact |
|---|---|
| Bastien Vignocchi | bastien.vignocchi@epitech.eu |
| Chloé Belin | chloe.belin@epitech.eu |
| Eva May | eva.may@epitech.eu |
| Anastasia Poirier | anastasia.poirier@epitech.eu |
