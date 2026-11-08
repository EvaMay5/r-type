# Scripting

The scripting module embeds [Lua](https://www.lua.org/manual/) through
[sol2](https://sol2.readthedocs.io/en/latest/). Game logic can be written in Lua scripts
and changed without recompiling.

Two libraries, so the headless server never needs SFML:

| Library | Contents |
|---|---|
| `r-engine-scripting` | `ScriptManager`, the `Script` component, `ScriptSystem`, bindings of the core (ECS, components, `Vector2`, `Quit`) |
| `r-engine-scripting-client` | `rengine::bindClientModules(engine)`: bindings of the input, audio and graphics modules |

Lua and sol2 come from vcpkg (`vcpkg.json`).

## Setup

Add the `ScriptManager` **after** the other modules, then bind the SFML modules on the client:

```cpp
#include "ScriptManager.hpp"
#include "ClientBindings.hpp"        // client only, link r-engine-scripting-client

engine.addModule<rengine::ResourceManager>("assets");
engine.addModule<rengine::GraphicsManager>();
engine.addModule<rengine::InputManager>();
engine.addModule<rengine::SoundManager>();
auto &scripts = engine.addModule<rengine::ScriptManager>("assets/scripts");
rengine::bindClientModules(engine);  // binds only the modules that were added

scripts.loadScript("setup", "setup.lua");
scripts.loadScript("player", "player.lua");
scripts.runScript("setup", 3);       // arguments are received in Lua with `...`
engine.run();
```

| `ScriptManager` | |
|---|---|
| `loadScript(name, path)` | Compiles `root / path` and stores it as `name`. Returns `false` (and prints why) on error. |
| `runScript(name, args...)` | Runs it with these arguments. Lua errors are printed, not thrown; returns `false` on error. |
| `getScript(name)` | The `sol::protected_function`, to get return values: `int n = scripts.getScript("setup")(3);` |
| `lua()` | The `sol::state`, to expose your own types and functions. |
| `bindComponent<C>("Name")` | Exposes `GetName`, `AddName`, `RemoveName` for a component already registered as a usertype. |

## Script component

An entity with a `Script` component runs that script every tick, with the entity as argument.
`ScriptSystem` runs in `PreUpdate`, so scripts change velocities before `PositionSystem`
moves the entities.

```cpp
r.addComponent(ship, rengine::Script("player"));
```

```lua
-- assets/scripts/player.lua
local entity = ...
local velocity = GetVelocity(entity)

velocity.x = 0
if KeyIsDown(KEYBOARD.LEFT) then velocity.x = -5 end
if KeyIsDown(KEYBOARD.RIGHT) then velocity.x = 5 end
if KeyIsDown(KEYBOARD.SPACE) then PlaySound("shoot.wav") end
if KeyIsDown(KEYBOARD.ESCAPE) then Quit() end
```

## Lua API

Entities are integers.

| Engine | |
|---|---|
| `Spawn()` | New entity |
| `Kill(e)` | Destroys the entity and its components |
| `Quit()` | Stops the engine |
| `GetTick()`, `GetWorldSize()` | Current tick, world size (`Vector2`) |
| `LoadScript(name, path)`, `RunScript(name, ...)` | Same as the C++ methods |

Components: `Get<C>(e)` returns the component **by reference** (or `nil` if the entity has
none), so `GetTransform(e).position.x = 10` moves the entity. `Add<C>(e, C.new(...))` adds it
and returns it; `Remove<C>(e)` removes it.

| Component | Constructors (`.new`) | Fields |
|---|---|---|
| `Transform` | `()`, `(x, y)`, `(x, y, rotation)`, `(x, y, rotation, scale)`, `(x, y, rotation, sx, sy)` | `position`, `rotation`, `scale` |
| `Velocity` | `()`, `(x, y)` | `x`, `y` |
| `Life` | `(max)` | `currentLife`, `maxLife` |
| `Team` | `(id)` | `id` |
| `HitBox` | `(radius)`, `(w, h)`, `(w, h, offsetX, offsetY)` | `size`, `offset` |
| `NetworkIdentity` | `()`, `(netId, type)` | `netId`, `type` |
| `Script` | `(name)` | `name` |
| `Sprite` *(client)* | `(path)`, `(path, z)`, `(path, x, y, w, h)`, `(path, x, y, w, h, z)` | `zIndex`, `visible`, `:setTexture(path)`, `:setTextureRect(x, y, w, h)`, `:clearTextureRect()` |

`Vector2.new(x, y)` has `x`, `y`, `+`, `-`, `*` (by a number) and `==`.

| Client | |
|---|---|
| `KeyIsDown(key)`, `KeyIsUp(key)` | `KEYBOARD.A` … `KEYBOARD.Z`, `NUM0` … `NUM9`, `SPACE`, `ENTER`, `ESCAPE`, `TAB`, `BACKSPACE`, `LSHIFT`, `RSHIFT`, `LCONTROL`, `RCONTROL`, `LALT`, `RALT`, `LEFT`, `RIGHT`, `UP`, `DOWN` |
| `PlaySound(path [, volume])` | Sound effect, paths relative to the `ResourceManager` root |
| `PlayMusic(path [, volume])`, `StopMusic()`, `SetMasterVolume(v)` | Music |
| `SetTitle(title)` | Window title |

> **References:** a component returned by `Get<C>` points into the component array. Adding a
> component of the same type to a new entity can move that array: get the component again
> instead of keeping it across `Add<C>` calls. Spawning anything (`Instantiate`,
> `SpawnProjectile`, `SpawnEnemy`...) adds components too: fetch them again after a spawn.

### R-Type server

The server loads every `*.lua` of `assets/scripts` under its file name without extension
(`bioBoss.lua` → `"bioBoss"`), so a script can be attached as `"Script": "bioBoss"` or
called with `RunScript("bioBoss", ...)`.

Every room has its own `World` and so its own Lua state: the scripts are loaded once per
room, the functions below act on that room's game only, and globals (such as a script's
state tables) are never shared between rooms.

| Function | |
|---|---|
| `SpawnEnemyMissile(x, y, vx, vy)` | Enemy missile, `(x, y)` is its top-left corner |
| `SpawnProjectile(kind, x, y, vx, vy)` | `kind` = `"missile"`, `"fireball"`, `"orb"`, `"spinner"`, `"rocket"` or `"plasma"`, centred on `(x, y)`; returns the entity or `nil` |
| `Instantiate(prefab, x, y)` | Spawns a server prefab at `(x, y)`; returns the entity or `nil` |
| `SpawnEnemy(prefab, x, y)` | Same, destroyed once 80 units out of the screen |
| `GetPlayerPositions()` | Table of `Vector2`: top-left corner of each player ship |
| `GetPlayerCenters()` | Table of `Vector2`: hitbox centre of each player ship |
| `Destroy(e)` | Removes a replicated entity without a kill (no `DeathEvent`), e.g. a mine that bursts |
| `Explode(x, y [, big])` | Explosion effect centred on `(x, y)` |
| `SetInvincible(e, on)` | Adds or removes `Invinsible` |
| `SetNetState(e, value)` | Sets the `state` byte replicated to the clients |

Scripts attached to many entities keep their per-entity state in a global table keyed by
entity **and** checked against `GetNetworkIdentity(e).netId`, because entity indices are
recycled (see `enemy.lua`, `bioBossSpinner.lua`).

## Exposing game types

```cpp
auto &lua = scripts.lua();
lua.new_usertype<rtype::PlayerShip>("PlayerShip", sol::constructors<rtype::PlayerShip()>());
scripts.bindComponent<rtype::PlayerShip>("PlayerShip");   // GetPlayerShip, AddPlayerShip, RemovePlayerShip
lua.set_function("Log", [](std::string const &s) { std::cout << s << std::endl; });
```
