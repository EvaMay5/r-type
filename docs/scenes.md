# Scenes

A **scene** is one state of the game: the lobby, a level, the game over screen. Each scene
is a JSON file loaded at runtime, so adding a level or changing its waves needs no
recompilation.

| Library | Contents |
|---|---|
| `r-engine-scene` | `SceneManager`, `ISceneBehavior`, the `SceneOwned` component, the `SceneChanged` event, the core component readers, the `timer` behavior. Headless. |
| `r-engine-scene-client` | `rengine::registerClientSceneBindings(scenes, engine)`: `Sprite` and `ScrollingBackground` readers, `music` behavior |

## Setup

```cpp
#include "SceneManager.hpp"

auto &scenes = engine.addModule<rengine::SceneManager>("assets/scenes", "assets/prefabs");
rengine::registerClientSceneBindings(scenes, engine); // client only, link r-engine-scene-client
scenes.changeScene("lobby");                          // loaded at the start of the first tick
engine.run();
```

## Scene files

`<scenesRoot>/<name>.json`; the scene's name is the file name.

```json
{
  "entities": [
    { "prefab": "background" },
    { "prefab": "enemy", "components": { "Transform": { "x": 400, "y": 120 } } },
    { "components": { "Transform": { "x": 0, "y": 0 }, "Velocity": { "x": -1 } } }
  ],
  "behaviors": [
    { "type": "waves", "waves": [ { "at": 0, "prefab": "enemy", "count": 3, "interval": 90 } ] },
    { "type": "loseWhenNoPlayers" }
  ],
  "transitions": { "won": "level2", "lost": "gameover" }
}
```

| Key | Meaning |
|---|---|
| `entities` | Spawned when the scene is entered, killed when it is left. |
| `behaviors` | The scene's logic: C++ objects built from these entries (see below). |
| `transitions` | Maps an outcome reported by the logic to the next scene. |

Comments (`//`, `/* */`) are allowed.

## Prefabs

`<prefabsRoot>/<name>.json` describes an entity once, so scenes and code can spawn it by name:

```json
{ "components": { "Transform": {}, "Velocity": { "x": -2 }, "HitBox": [36, 36], "Life": 3 } }
```

An entity's `components` are merged over its prefab's (JSON merge patch): a key overrides
the prefab's, `null` removes the component. From code:

```cpp
scenes.instantiate("enemy", {{"Transform", {{"x", 400}, {"y", 120}}}}); // dies with the scene
scenes.instantiate("player", {}, false);                               // survives scene changes
```

Prefabs are read again on every scene change, so they can be edited while the game runs.

## Components

Each component name in the JSON maps to a **reader** that turns its parameters into the
component. A module or a game registers readers for its own components:

```cpp
scenes.registerComponent<Speed>("Speed", [](nlohmann::json const &p) {
    return Speed{p.value("value", 1.f)};
});
```

The component must also be registered in the `Registry`. Readers already provided:

| Name | JSON | Provided by |
|---|---|---|
| `Transform` | `{ "x", "y", "rotation", "scale": 2 \| [sx, sy] }` | scene |
| `Velocity` | `{ "x", "y" }` | scene |
| `HitBox` | `[w, h]` or `{ "size": [w, h], "offset": [x, y] }` or `{ "radius": r }` | scene |
| `Life`, `Damages`, `Heal`, `Team` | a number | scene |
| `KeepInWindow`, `Invinsible`, `Projectile` | `{}` | scene |
| `KillWhenOutOfWindow` | `{ "margin": 0 }` | scene |
| `Sprite` | `{ "texture": "x.png", "z": 0, "rect": [x, y, w, h], "repeated": false }` | scene-client |
| `Text` | `{ "text": "LEVEL 1", "font": "fonts/r-type.otf", "size": 24, "z": 0, "visible": true }` | scene-client |
| `ScrollingBackground` | `{ "frameDuration": 50 }` | scene-client |
| `NetworkIdentity` | `{ "type": "Enemy" }` (a fresh netId is assigned) | R-Type server |
| `Script` | `"enemy"` | R-Type server |
| `PlayerInput` | `{}` | R-Type server |

## Behaviors

A behavior is a C++ class holding a piece of scene logic. The JSON only says **which**
behavior to run and **with which parameters**; the code is written once and reused by every
scene.

```cpp
class BossBehavior : public rengine::ISceneBehavior
{
public:
    explicit BossBehavior(nlohmann::json const &params) :
        _prefab(params.at("prefab").get<std::string>())
    {}

    void onEnter(rengine::SceneManager &scenes, rengine::Engine &) override
    {
        _boss = scenes.instantiate(_prefab);
    }
    void onUpdate(rengine::SceneManager &scenes, rengine::Engine &engine) override
    {
        if (/* the boss is dead */)
            scenes.emit("won");   // the scene's "transitions" decide what comes next
    }

private:
    std::string _prefab;
    std::optional<rengine::entity_t> _boss;
};

scenes.registerBehavior("boss", [](nlohmann::json const &p) {
    return std::make_unique<BossBehavior>(p);
});
```

```json
"behaviors": [ { "type": "boss", "prefab": "boss1" } ]
```

When the scene is entered, each entry's `type` is looked up and its factory is called with
the whole entry. The objects live as long as the scene: `onEnter`, then `onUpdate` every
tick (`PostUpdate` stage), then `onExit`.

Behaviors never name the next scene: they `emit` an outcome (`"won"`, `"lost"`...). The same
behavior can then end level 1 or level 5; only the scene files define the order.

| Behavior | Parameters | Emits | Provided by |
|---|---|---|---|
| `timer` | `ticks`, `emit` (default `"done"`) | after `ticks` ticks | scene |
| `music` | `file`, `volume` or `stop: true` | | scene-client |
| `waves` | `waves: [{ at, prefab, count, interval, x?, y?, components?, afterClear? }]`, `wrap`, `delay` (ticks, default 0), `emit` (default `"won"`) | `delay` ticks after every wave is spawned and dead | R-Type server |
| `loseWhenNoPlayers` | `emit` (default `"lost"`) | no player ship left | R-Type server |
| `returnToLobby` | | | R-Type server |
| `hideWorld` | | | R-Type server: while the scene runs, clients receive no entities and player input is ignored |

## Scene changes

`changeScene(name)` and `emit(outcome)` only request a change. It is applied at the start of
the next tick:

1. The new file is read and its behaviors built. On any error the change is cancelled,
   the error is logged and the current scene keeps running.
2. The old behaviors' `onExit` runs, and every entity with `SceneOwned` is killed: the scene's
   entities, its prefabs, and the entities given to `scenes.track(entity)` (e.g. missiles).
3. The new entities are spawned, the behaviors' `onEnter` runs and `SceneChanged` is
   published.

Entities without `SceneOwned`, such as the player ships, survive scene changes.

## R-Type

```
assets/scenes/server/   lobby, level1, level2, level3, level4, gameover   gameplay
assets/scenes/client/   same names, plus menu                             visuals, music
assets/prefabs/server/  player, enemy, zigzag, seeker, walker, mine, hopper, gunship,
                        boss-1, bossMissile, bioBoss
assets/prefabs/client/  background
```

```mermaid
flowchart LR
    lobby -- "levelN (chosen by the owner)" --> startLvlN -- done --> levelN
    level1 -- won --> startLvl2
    level2 -- won --> startLvl3
    level3 -- won --> startLvl4
    level4 -- won --> gamewon -- done --> lobby
    level1 & level2 & level3 & level4 -- lost --> gameover -- done --> lobby
```

- The server drives the game. Every room has its own `SceneManager` (in its `World`), so
  each room is in its own scene. When every member of a room is ready, its world emits
  `levelN`, N being the level the owner chose (1 to 4); `lobby.json` maps each of these
  outcomes to the matching `startLvlN` scene, so the game then goes on level after level.
- The client shows its `menu` scene while it is in no room. It has no server counterpart.
- Each `RoomState` packet carries the server's scene name: it is sent on every scene change
  and every 500 ms. The client then loads its own file with the same name.
- To add a level, write `levelN.json` on both sides and point a `transitions` entry at it.

`waves` options:

- `components`: overrides merged into the prefab, e.g. `{ "Life": 200, "Script": "bioBossHard" }`.
- `afterClear: true`: the wave waits until every other wave is spawned and dead, then starts
  `at` ticks later. The regular enemies wrap around the screen until killed, so the boss only
  arrives once the players have cleared them.
- `delay`: the outcome is emitted `delay` ticks after the last kill (level4 uses 150 so the
  boss explosion can play).

### Enemies

Each enemy is a server prefab with a Lua script of the same name. The levels introduce them
progressively: level1 adds zigzags and seekers, level2 mines and walkers, level3 hoppers and
a gunship, and level4 mixes everything and ends on two gunships.

| Prefab | Sprite | Life | Behaviour |
|---|---|---|---|
| `enemy` | `enemy.gif` | 1 | Flies left on a sine wave. |
| `zigzag` | `zigzag.gif` | 1 | Fast; bounces diagonally between the top and the bottom, with a short dash every few seconds. |
| `seeker` | `seeker.gif` | 2 | Homes on the nearest ship with a limited turn rate for ~5 s, then keeps its heading. |
| `walker` | `walker.gif` | 3 | Walks on the floor toward the ships, stops, aims (its pose follows the aim) and fires two rockets. |
| `mine` | `mine.gif` | 2 | Drifts slowly; arms when a ship comes within 120 units (or after 5 s), then bursts into a ring of 8 plasma balls. |
| `hopper` | `hopper.gif` | 3 | Jumps along the floor toward the ships; after landing it fires a spread of 3 plasma balls. |
| `gunship` | `gunship.gif` | 16 (+50% per extra player) | Stops near the right edge, follows the ships vertically, alternates plasma fans and rocket bursts, and retreats after ~18 s. |

Their projectiles are `SpawnProjectile` kinds: `"rocket"` (its `state` byte is its heading,
see the [protocol](protocol.md)) and `"plasma"`. The client picks the sprite, the animation
and the clip of each `state` value of these types in `GameClient::loadEnemyVisuals`.

### Bosses

- **level2** ends with the original boss (`boss-1` prefab, `boss.lua`), and **level3** with
  the bio-mechanical boss (`bioBoss` prefab, `bioBoss.lua` run at difficulty 3 by
  `bioBossHard.lua`) with 120 life, plus 60% per extra player.
  - It is `Invinsible` while its chest is closed. Every few seconds the chest opens, a
    creature emerges, and only then can it be damaged.
  - Three phases by remaining life (above 2/3, 2/3 to 1/3, below 1/3), each with a denser
    attack cycle: aimed fireball fans, orbs from the open chest, weaving spinners (with
    `bioBossSpinner.lua`), summoned enemies, and a charge across the screen. A phase change
    waits for the chest to close and is announced by a radial fireball burst.
- When a boss is killed, it explodes in a chain and every enemy and enemy projectile on
  screen is destroyed. Killed enemies and ships leave a small explosion, a gunship a big one.
