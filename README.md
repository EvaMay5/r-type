# R-Type

A remake of the classic horizontal shoot'em up **R-Type**, built on top of our own
C++ game engine, **R-Engine**.

The game is client/server: the **server** runs the simulation, the **client** only
renders what the server sends and sends the player's inputs. They talk over UDP with our
own binary protocol (see [Networking](docs/network.md)).

| Folder        | What it is                                                                 |
|---------------|----------------------------------------------------------------------------|
| `R-engine/`   | Our game engine: a core (ECS, events, gameplay systems, fixed-tick loop) plus optional modules: network, resources, graphics, input, audio. |
| `R-type/`     | The game: `server/`, `client/` and `common/` (the protocol, shared by both). |
| `tests/`      | Unit tests and an end-to-end test (run with `ctest`).                      |

> **Status:** work in progress. A lobby with up to 4 players in one room, enemies,
> missiles, scrolling background, music. The server hosts one room at a time for now.

---

## Requirements

| Tool      | Version                        |
|-----------|--------------------------------|
| C++       | C++20 compiler (GCC, Clang, MSVC) |
| CMake     | 3.25 or newer                  |
| Ninja     | any recent version (`sudo apt install ninja-build`) |
| vcpkg     | any recent version, with `VCPKG_ROOT` set |

Dependencies are installed automatically by vcpkg (see `vcpkg.json`):

- [SFML 3](https://www.sfml-dev.org/) — graphics, window, audio
- [Asio](https://think-async.com/Asio/) (standalone, no Boost) — networking

**Supported platforms:** Linux and Windows (tested). On Windows you only need Visual
Studio 2022 and Git: see [Building on Windows](docs/windows.md).

---

## Build

```sh
export VCPKG_ROOT=/path/to/vcpkg      # once, if not already set
cmake -B build --preset debug         # or --preset release
cmake --build build
cd build && ctest                     # optional: run the tests
```

This creates `build/R-type/r-type_server` and `build/R-type/r-type_client`.

**On Windows**, double-click `scripts\windows-build.bat` (or run
`.\scripts\windows-build.ps1`): it sets up everything and builds
`build\windows-release\R-type\r-type_server.exe` and `r-type_client.exe`. Details and
troubleshooting in [Building on Windows](docs/windows.md).

**Server only** (e.g. on a machine without a screen): add `-DRTYPE_BUILD_CLIENT=OFF`. The
server does not use SFML at all, and vcpkg will not install it.

## Run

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
when ready; the game starts when everybody is ready, and goes back to the room when
every ship is destroyed. The window title shows the room and who is ready.

### Controls

| Key          | Action                      |
|--------------|-----------------------------|
| Enter        | Ready / not ready (in room) |
| Arrow keys   | Move the ship               |
| Space        | Shoot (one missile per press) |
| Escape / close window | Quit               |

---

## Project layout

```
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
│       └── audio/      SoundManager (SFML)
├── R-type/
│   ├── common/src/     Protocol (packets) and Movement, shared by server and client
│   ├── server/src/     GameServer, Lobby, server components and systems
│   └── client/src/     GameClient, client components and systems
├── tests/              Protocol unit tests, end-to-end test
├── assets/             Images and sounds
├── docs/               Developer documentation
├── CMakeLists.txt
├── CMakePresets.json
└── vcpkg.json
```

---

## Documentation

The developer documentation is in [`docs/`](docs/index.md):

- [Architecture](docs/architecture.md): how the engine is organised and how a frame runs
- [ECS](docs/ecs.md): entities, components and systems
- [Events](docs/events.md): the event bus and the events it carries
- [Networking](docs/network.md): the packets, the lobby, lag, and the tests
- [How-to guides](docs/how-to.md): step-by-step tutorials (new component, new system, sounds, ...)
- [Contributing](docs/contributing.md): branches, commits and pull requests
- [Coding style](docs/coding-style.md): clang-format, run `./scripts/format.sh` before each commit
- [Building on Windows](docs/windows.md): the Windows build script and troubleshooting
- [Playing over a network](docs/network-play.md): several computers, Linux and Windows, and the "connecting..." problem

The docs are plain Markdown, so you can read them on GitHub. To browse them as a
website with search, first install MkDocs and the `pymdown-extensions` plugin
(needed for the diagrams). Pick **one** of these:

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

> On recent Ubuntu/Debian, `pip install` fails with an `externally-managed-environment`
> error. Use `apt` or `pipx` as shown above.

---

## Authors

Epitech PGE3 2026 — R-Type team.
Bastien Vignocchi - bastien.vignocchi@epitech.eu
Chloé Belin - chloe.belin@epitech.eu
Eva May - eva.may@epitech.eu
Anastasia Poirier - anastasia.poirier@epitech.eu
