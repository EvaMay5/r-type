# R-Type

A remake of the classic horizontal shoot'em up **R-Type**, built on top of our own
C++ game engine, **R-Engine**.

The game is client/server: the **server** runs the simulation, the **client** only
renders what the server sends and sends the player's inputs. They talk over UDP with our
own protocol, [RTNP v1](R-Type-Network-Protocol-RTNP.md).

| Folder        | What it is                                                                 |
|---------------|----------------------------------------------------------------------------|
| `R-engine/`   | Our game engine: a core (ECS, events, gameplay systems, fixed-tick loop) plus optional modules: network, resources, graphics, input, audio. |
| `R-protocol/` | The network protocol (encoding, messages, reliability), shared by client and server. |
| `R-type/`     | The game: `server/`, `client/` and `common/`.                              |
| `tests/`      | Unit tests and an end-to-end test (run with `ctest`).                      |

> **Status:** work in progress. Up to 4 players in one room, 10 waves of enemies, lives,
> scores. The server hosts one room at a time for now.

---

## Requirements

| Tool      | Version                        |
|-----------|--------------------------------|
| C++       | C++20 compiler (GCC, Clang, MSVC) |
| CMake     | 3.20 or newer                  |
| vcpkg     | any recent version, with `VCPKG_ROOT` set |

Dependencies are installed automatically by vcpkg (see `vcpkg.json`):

- [SFML 3](https://www.sfml-dev.org/) — graphics, window, audio
- [Asio](https://think-async.com/Asio/) (standalone, no Boost) — networking

**Supported platforms:** Linux (tested). Windows should work through vcpkg and CMake
but has not been verified yet.

---

## Build

```sh
export VCPKG_ROOT=/path/to/vcpkg      # once, if not already set
cmake -B build --preset debug         # or --preset release
cmake --build build
cd build && ctest                     # optional: run the tests
```

This creates `build/R-type/r-type_server` and `build/R-type/r-type_client`.

**Server only** (e.g. on a machine without a screen): add `-DRTYPE_BUILD_CLIENT=OFF`. The
server does not use SFML at all, and vcpkg will not install it.

## Run

Start the server, then one client per player (up to 4), **from the root of the
repository** so the `assets/` folder is found:

```sh
./build/R-type/r-type_server [port]                # default port 4242
./build/R-type/r-type_client [host] [port] [name]  # default 127.0.0.1 4242 Player
```

The first client creates the room, the next ones join it. Each player presses **Enter**
when ready; the game starts when everybody is ready. The window title shows the room,
then the wave, lives and scores.

### Controls

| Key          | Action                      |
|--------------|-----------------------------|
| Enter        | Ready / not ready (in room) |
| Arrow keys   | Move the ship               |
| Space (hold) | Shoot                       |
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
├── R-protocol/src/     RTNP v1: Codec, Header, Messages, OpcodeTable, Connection
├── R-type/
│   ├── common/         Constants and ship movement shared by server and client
│   ├── server/src/     Server, Lobby, Game, server components and systems
│   └── client/src/     Client, WorldMirror, ShipPrediction, client components and systems
├── tests/              Protocol unit tests, fuzzing, end-to-end test
├── assets/             Images and sounds
├── docs/               Developer documentation
├── R-Type-Network-Protocol-RTNP.md   The protocol specification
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
- [Networking](docs/network.md): how the code implements the protocol, and the tests
- [How-to guides](docs/how-to.md): step-by-step tutorials (new component, new system, sounds, ...)
- [Contributing](docs/contributing.md): branches, commits and pull requests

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
