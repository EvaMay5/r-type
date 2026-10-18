# R-Type

A remake of the classic horizontal shoot'em up **R-Type**, built on top of our own
C++ game engine, **R-Engine**.

The project has two parts:

| Folder      | What it is                                                                 |
|-------------|----------------------------------------------------------------------------|
| `R-engine/` | A reusable game engine (static library): ECS, rendering, input, sound, events, resources, networking. |
| `R-type/`   | The game itself, written with the engine: an authoritative server and a graphical client. |

> **Status:** work in progress. Up to 4 players join a server over UDP, move, shoot and
> fight waves of Bydos. The server is authoritative; clients only send their inputs.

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
cmake --preset debug                  # or release
cmake --build --preset debug
```

The executables are created in `build/debug/R-type/` (or `build/release/R-type/`):
`r-type_server` and `r-type_client`.

## Run

Start a server, then one client per player. Run them **from the root of the
repository**, so the `assets/` folder is found:

```sh
./build/debug/R-type/r-type_server [port]                  # default port 4242, no window
./build/debug/R-type/r-type_client [host] [port] [name]    # default 127.0.0.1 4242 Player
```

Each player gets a ship of a different color. If a client crashes, the server keeps
running and tells the other players. Stop the server with `Ctrl-C`.

## Tests

```sh
cd build/debug && ctest --output-on-failure
```

### Controls

| Key          | Action        |
|--------------|---------------|
| Arrow keys   | Move the ship |
| Space (hold) | Shoot         |
| Close window | Quit          |

---

## Project layout

```
.
├── R-engine/           Game engine (static library)
│   └── src/
│       ├── ecs/        Entity, SparseArray, Registry
│       ├── components/ Engine components (Transform, Sprite, Velocity, ...)
│       ├── systems/    Engine systems (Draw, Position, Collision, ...)
│       ├── event_bus/  EventBus and engine events
│       ├── graphics/   GraphicsManager (window + rendering)
│       ├── input/      InputManager (keyboard, window events)
│       ├── sound/      SoundManager (sound effects + music)
│       ├── resources/  ResourceManager (textures, sounds, fonts)
│       └── network/    NetServer, NetClient, protocol, replication
├── R-type/             The game (uses R-engine)
│   ├── common/         Shared by client and server: ids, messages, replicated components
│   ├── server/         r-type_server: game rules
│   └── client/         r-type_client: sprites, sounds, controls
├── tests/              Unit and network tests (CTest)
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
- [Networking](docs/network.md): what the engine does over the network, and how a game uses it
- [Protocol](docs/protocol.md): the binary protocol, byte by byte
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
