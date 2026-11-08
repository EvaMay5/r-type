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
| `KeepInWindow`, `Invinsible` | `{}` | scene |
| `KillWhenOutOfWindow` | `{ "margin": 0 }` | scene |
| `Sprite` | `{ "texture": "x.png", "z": 0, "rect": [x, y, w, h], "repeated": false }` | scene-client |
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
assets/scenes/server/   lobby, level1, level2, level3, gameover   gameplay
assets/scenes/client/   same names                                visuals, music
assets/prefabs/server/  player, enemy, miniboss, boss
assets/prefabs/client/  background
```

```mermaid
flowchart LR
    lobby -- start --> level1 -- won --> level2 -- won --> level3 -- won --> gameover
    level1 & level2 & level3 -- lost --> gameover -- "done (3 s)" --> lobby
```

- The server drives the game. When every member of the room is ready, the `Lobby` emits `start`.
- Each `RoomState` packet carries the server's scene name: it is sent on every scene change
  and every 500 ms. The client then loads its own file with the same name.
- To add a level, write `levelN.json` on both sides and point a `transitions` entry at it.
- A `waves` entry with `"afterClear": true` waits until every other wave is spawned and
  killed; its `at` then counts from that moment. `components` overrides the prefab's
  components for that wave. Each level ends this way with the boss:

```json
{ "prefab": "boss", "afterClear": true, "at": 90, "x": 800, "y": 123,
  "components": { "Life": 90, "Script": "boss_normal" } }
```

### Boss

`boss.lua` drives it, with a difficulty from 1 to 3 given by `boss_easy`, `boss_normal` or
`boss_hard` (levels 1, 2, 3). Its life grows by 60% for each extra player.

- It is armoured (`Invinsible`) while its chest is closed: shots are absorbed. It takes
  damage only while the creature in its chest is out, and blinks when hit.
- Attacks: fireball fans from the beak, aimed orbs from the chest while open, weaving
  spinners from the tail, minions, and in its last phase a ram across the screen.
- It gets harder below 2/3 and 1/3 of its life (new attack cycle, faster and denser shots).
- When it dies it explodes in a chain, taking its projectiles and minions with it; the
  `waves` `delay` lets the explosion play before the next level.
