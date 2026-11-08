# Boss: reproduction spec

This document describes a complete end-of-level boss for R-Type: art, protocol, server, Lua AI,
client rendering, level wiring, and how it was tested. Another agent should be able to rebuild
it from this file alone.

> **Baseline.** It was written against commit `3bc386a` (scene system merged). `main` has moved
> since then and has its own simpler boss (`assets/scripts/boss.lua` using `Instantiate`,
> `bossMissile` prefab, `level4`). Before reproducing, read the current code and either
> replace that boss or merge the two. Names below (`GameServer`, `WavesBehavior`,
> `SnapshotSystem`, `GameClient`…) are the ones that existed at the baseline.

Project rules that apply to every change:
- **No raw pointers**, no `new`/`delete` (user rule). Use references, `std::optional`,
  smart pointers, `std::string` instead of `char const *`.
- Server is authoritative, 60 ticks/s, world is 800×450, client window 1600×900.
- Don't commit unless asked.

---

## 1. Design overview

A large bio-mechanical creature (155×204 sprite) that enters from the right and hovers on the
right side of the screen.

- **Armour mechanic:** it is invincible (`Invinsible` component) while its chest is closed:
  player missiles are absorbed (they die on contact, the boss loses nothing). Every few
  seconds the chest opens, a creature emerges, and *only then* can it be damaged.
- **Three phases** by remaining life: > 2/3, 2/3–1/3, < 1/3. Each phase has its own attack
  cycle, denser and faster. A phase change happens only while the chest is closed, and is
  announced by a 16-fireball radial burst.
- **Difficulty 1–3** (one per level: easy/normal/hard) scales projectile counts, speeds and
  cadence.
- **Life scales with player count:** +60% max life per extra player (computed on the first tick).
- **Feedback:** chest open/close animation, sprite blinks while being hit, red health bar at
  the top of the screen.
- **Death:** a chain of 16 explosions over ~1.5 s ending with a big one at the centre; every
  enemy projectile and every regular enemy on screen is destroyed with a small explosion. The
  level ends 150 ticks (2.5 s) after the boss dies so the explosion can play.
- The boss appears at the end of **every** level, once all other waves are spawned and killed.

### Attacks

| Attack | Chest | What it does |
|---|---|---|
| `fan` | closed | `2 + difficulty` volleys, one every `34 - 4·difficulty` ticks, of `min(11, 3 + phase + difficulty)` fireballs from the beak, aimed at a random player, spread `14 - difficulty` degrees apart, every other volley offset by half a spread. Speed `2.2 + 0.3·difficulty`. |
| `open` | opens | Opening animation 40 ticks (still invincible) → open for `230 - 30·phase` ticks (vulnerable) → closing 40 ticks (invincible again). While open: an aimed orb from the chest every `32 - 4·difficulty - 3·phase` ticks (speed `2.8 + 0.4·difficulty`); from phase 2, two extra orbs at ±0.25 rad (speed `2.6 + 0.4·difficulty`). Phase 3 adds a sweeping spiral: every `10 - difficulty` ticks an orb at `π + sin(s)·1.3` with `s += 0.45` (speed `2.0 + 0.2·difficulty`). |
| `spinners` | closed | `2 + phase + difficulty` spinners from the tail, one every `22 - 2·difficulty` ticks, alternating heights (0 / −60 px). They fly left at `-1.8 - 0.3·difficulty` and weave vertically (script `boss_spinner`). Ends 30 ticks after the last one. |
| `summon` | closed | Spawns two regular `enemy` prefabs just above and below the boss (with `KillWhenOutOfWindow`, margin 80). Lasts 40 ticks. |
| `charge` | closed | 50-tick wind-up shake (vx alternates ±2 every 2 ticks), then rams left at `-5 - difficulty` px/tick until x ≤ 180, fires a ring of `8 + 2·difficulty` fireballs (speed 2.2) from the chest, then returns at +2.5 px/tick to its home x. |
| `rest` | closed | Pause of `50 - 10·difficulty` ticks. |

Attack cycles (looped; restart at step 0 on a phase change):

```
phase 1: fan, rest, open, rest, spinners, rest, open, rest
phase 2: summon, fan, rest, open, spinners, rest, fan, open, rest
phase 3: charge, rest, open, fan, spinners, open, rest
```

Movement: during the fight (except `charge`) it drifts to `homeX = worldW - 155 - 20` and sways
vertically around `homeY = (worldH - 204) / 2` with amplitude `30 + 25·phase`
(`targetY = homeY + sin(clock / 70) · amplitude`, velocity = 5% of the distance each tick).
Entry: moves left at 1.2 px/tick until x ≤ homeX.

Life per level: 60 (level 1, `boss_easy`), 90 (level 2, `boss_normal`), 120 (level 3,
`boss_hard`), before player scaling. All boss projectiles deal 3 damage (a player ship has 3
life, so one hit kills, same as the existing enemy missiles).

---

## 2. Assets

Copy from `assets/tmp/` into `assets/` with a coherent name (user rule) before using:

| New file | Source | Content used |
|---|---|---|
| `assets/boss.gif` | `r-typesheet30.gif` (669×2085) | boss frames + its projectiles |
| `assets/explosions.gif` | `r-typesheet44.gif` (652×164) | small and big explosions |
| `assets/effects.gif` | `r-typesheet43.gif` (400×85) | the red bar used as health bar |

### Exact rects (x, y, w, h), all verified to have no neighbour bleed

**Boss frames** in `boss.gif`: 4 columns × 9 rows, each frame 155×204.
Columns x = `27, 189, 351, 513`; rows y = `2, 217, 430, 644, 861, 1073, 1285, 1498, 1711`.
Row 0 is the closed chest; going down column 0, the chest bulges (row 1), cracks (row 2) and
a creature emerges (rows 3–8). The 4 frames of a row are subtle variations.

| Clip | Frames | ms/frame | Loop |
|---|---|---|---|
| `idle` | row 0, columns 0–3 | 160 | yes |
| `open` | column 0, rows 1→8 | 80 | no |
| `openIdle` | row 8, columns 0,1,2,3,2,1 | 90 | yes |
| `close` | column 0, rows 7→0 | 80 | no |

8 frames × 80 ms ≈ 40 ticks, so the server's opening/closing time (40 ticks) matches the clip.

**Projectiles** (in `boss.gif`):
- Fireball (static): `(544, 2000, 16, 15)`.
- Orb (spinning ball with a green eye): 9 frames `(508 + 18·i, 2045, 16, 16)`, 50 ms, loop.
- Spinner (crescent): 4 frames at x = `576, 599, 623, 646`, y = 2063, size 22×21, 70 ms, loop.

**Explosions** (in `explosions.gif`):
- Small: 6 frames at x = `130, 162, 194, 228, 261, 294`, y = 1, 32×32, 60 ms, no loop.
- Big: 3 growing frames at x = `130, 196, 260`, y = 34, 64×64, then 6 fading frames
  `(1 + 65·i, 99, 64, 64)` for i = 0..5; 55 ms, no loop.

**Health bar** (in `effects.gif`): `(1, 41, 48, 4)`, a red bar stretched horizontally.

Anchor points inside the boss frame (relative to its top-left corner):
beak `(6, 50)`, chest creature `(70, 112)`, tail `(30, 185)`.

---

## 3. Protocol (`R-type/common/src/Protocol.hpp/.cpp`)

- Bump `VERSION` (4 → 5): old clients/servers can no longer talk to new ones.
- New `EntityType` values: `Boss = 5`, `BossFireball = 6`, `BossOrb = 7`, `BossSpinner = 8`,
  `Explosion = 9`, `BigExplosion = 10`.
- New boss state byte:

```cpp
enum BossState : std::uint8_t {
    BossClosed = 0, BossOpening = 1, BossOpen = 2, BossClosing = 3,
    BossAnimationMask = 0x0F,
    BossHurt = 1 << 7,
};
```

- `EntityState` gains two bytes, written/read after `x`, `y`:
  `std::uint8_t state = 0;` (type-specific, e.g. `BossState`) and `std::uint8_t health = 0;`
  (remaining life in percent, 0 for entities without `Life`). `ENTITY_STATE_SIZE` 13 → 15.
- Consequence: a 1400-byte snapshot now fits 92 entities instead of 106. With 3 players the
  boss fight peaked at 88. **4 players can exceed it** (entities past the limit are dropped
  and flicker on clients). Consider splitting snapshots across several packets.
- Update `docs/network.md` (snapshot layout, entity type list, meaning of `state`/`health`).

---

## 4. Server

### Components (`R-type/server/src/components/`)

```cpp
struct NetState { std::uint8_t value = 0; };   // sent as EntityState::state
struct Lifetime { int ticks = 0; };            // destroyed when it reaches 0 (effects)
```

Register both in the `GameServer` constructor. Add a scene reader for `"NetState"`
(number or `{ "value": n }`) in `ServerSceneBindings.cpp`, and map the name `"Boss"` in the
`NetworkIdentity` type parser.

### `GameServer` additions

- `std::optional<std::size_t> spawnProjectile(net::EntityType type, float x, float y, float vx, float vy)`:
  `(x, y)` is the **centre**. Per-type spec (sprite size, hitbox size, life):

  | Type | Sprite | Hitbox (centred in sprite) | Life |
  |---|---|---|---|
  | `BossFireball` | 16×15 | 12×11 | 1 |
  | `BossOrb` | 16×16 | 12×12 | 1 |
  | `BossSpinner` | 22×21 | 16×16 | 1 |
  | `EnemyMissile` | 16×4 | 16×4 | 1 |

  Each one gets Transform (centre − sprite/2), Velocity, HitBox with offset
  `(sprite − hitbox)/2`, `Damages(3)`, `Life`, `Team(ENEMY_TEAM)`,
  `KillWhenOutOfWindow{margin = 40}`, and is tracked by the scene (`SceneManager::track`).
  (Spinners originally had life 2; it was reduced to 1 because surviving a hit looked like a
  collision bug.)
- `scheduleExplosion(Vector2f center, bool big, int delay = 0)` + `updateScheduledEffects()`:
  a vector of pending explosions, decremented each tick, spawned when due. Cleared in
  `stopPlaying()`.
- `spawnExplosion(center, big)`: replicated entity of type `Explosion` (32×32) or
  `BigExplosion` (64×64) placed at centre − size/2, with `Lifetime{24}` or `Lifetime{30}`,
  scene-tracked, no hitbox/team/life.
- `playerCenters()`: centres (hitbox centre) of all `Player` entities.
- `centerOf(entity)`: hitbox bounds centre, or position if no hitbox.
- **Death handling:** the `DeathEvent` subscription calls `onDeath(entity)` instead of
  `destroy` directly:
  - `KillWhenOutOfWindow` also publishes `DeathEvent`. Only explode on a **real kill**:
    the entity has `Life` and `currentLife <= 0`.
  - Killed `Boss` → `explodeBoss`. Killed `Enemy` or `Player` → one small explosion.
  - Then `destroy(entity)`.
- `explodeBoss(entity)`: 16 explosions at random points over the hitbox (x range extended
  30 px to the left), one every 6 ticks, every third one big, then a big one at the centre
  (delay 96). Then destroys every other entity whose type is an enemy projectile or `Enemy`,
  each with a small explosion delayed `1 + index % 20` ticks.

### `EffectSystem` (PostUpdate, registered **before** `SnapshotSystem`)

Each tick: decrements every `Lifetime`, destroys the expired ones, then calls
`server.updateScheduledEffects()`.

### `SnapshotSystem`

Fills `state` from `NetState` (0 if none) and `health` from `Life`:
`clamp(ceil(current·100 / max), 0, 100)`, 0 without `Life` or with `maxLife <= 0`.

### `WavesBehavior` (`R-type/server/src/behaviors/WavesBehavior.hpp`)

New options:
- Per wave `"components": {...}`: overrides passed to `scenes.instantiate(prefab, components)`.
- Per wave `"afterClear": true`: the wave starts unarmed. Each tick (after `forgetDead`), if
  `_alive` is empty and every armed wave has `left == 0`, all unarmed waves are armed and
  their `at` becomes `tick + at` (so `at` is a delay after the clear).
- Behavior-level `"delay"` (ticks, default 0): the outcome (`"won"`) is emitted `delay` ticks
  after the moment all waves are spawned and dead, instead of immediately.

### Lua bindings (`R-type/server/src/ServerScriptBindings.hpp/.cpp`)

`registerServerScriptBindings(ScriptManager&, GameServer&)`:

| Function | Description |
|---|---|
| `SpawnEnemyMissile(x, y, vx, vy)` | existing one, moved here; `(x, y)` is the top-left |
| `SpawnProjectile(kind, x, y, vx, vy)` | `kind` = `"missile"`, `"fireball"`, `"orb"`, `"spinner"`; centre; returns entity or `nil` |
| `SpawnEnemy(prefab, x, y)` | instantiates the prefab at `(x, y)` with `KillWhenOutOfWindow{margin 80}`; returns entity or `nil` |
| `GetPlayerPositions()` | `sol::as_table(server.playerCenters())`, a table of `Vector2` |
| `SetInvincible(e, on)` | adds / removes `rengine::Invinsible` |
| `SetNetState(e, value)` | sets the `NetState` byte |

`loadAllScripts(ScriptManager&)`: loads every `*.lua` in the scripts root under its stem name
(`boss.lua` → `"boss"`). `Main.cpp` calls both instead of the hard-coded
`SpawnEnemyMissile`/`loadScript("enemy")`. Add the `.cpp` to `r-type-server-core` in
`R-type/CMakeLists.txt`.

### Prefab `assets/prefabs/server/boss.json`

```json
{
  "components": {
    "NetworkIdentity": { "type": "Boss" },
    "Transform": {},
    "Velocity": {},
    "HitBox": { "size": [70, 180], "offset": [82, 12] },
    "Damages": 3,
    "Life": 60,
    "Team": 2,
    "Invinsible": {},
    "NetState": 0,
    "Script": "boss_easy"
  }
}
```

The hitbox covers the solid right half of the crescent (the art is 155×204). Touching the
boss kills a player.

### Level wiring (`assets/scenes/server/level{1,2,3}.json`)

Append to the `waves` list (Life/Script per level: 60/`boss_easy`, 90/`boss_normal`,
120/`boss_hard`), and set `"delay": 150` on the `waves` behavior:

```json
{ "prefab": "boss", "afterClear": true, "at": 90, "x": 800, "y": 123,
  "components": { "Life": 60, "Script": "boss_easy" } }
```

`y = (450 - 204) / 2 ≈ 123`. The enemies wrap around until killed, so the boss only arrives
once the players have cleared them.

---

## 5. Lua scripts (`assets/scripts/`)

### Pitfalls (both caused real bugs)

1. **`Script("name")` is not callable.** Use `Script.new("name")` with `AddScript`.
2. **Never keep a component reference across a spawn.** `Get<C>(e)` returns a pointer into a
   `std::vector`. Spawning anything (projectiles, enemies) can reallocate it, and the old
   reference then points to freed memory. Fetch components again on each use (helpers below).
3. Lua is 5.4: `math.atan(y, x)` takes two arguments; `/` is float division.

### Difficulty wrappers

`boss_easy.lua`, `boss_normal.lua`, `boss_hard.lua`, each:

```lua
-- Boss of a level, difficulty N of 3 (see boss.lua).
local entity = ...
RunScript("boss", entity, N)
```

### `boss_spinner.lua` (attached to each spinner)

```lua
local entity = ...

local AMPLITUDE = 2.2
local PERIOD = 70

Spinners = Spinners or {}

local velocity = GetVelocity(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Spinners[entity]

if state == nil or state.netId ~= netId then
    state = { netId = netId, t = (netId % 2) * PERIOD / 2 }
    Spinners[entity] = state
end

state.t = state.t + 1
velocity.y = math.sin(state.t * 2 * math.pi / PERIOD) * AMPLITUDE
```

Per-entity Lua state is keyed by entity index **and** checked against `netId`, because
indices are recycled.

### `boss.lua`

```lua
-- Boss AI, run every tick by the server: RunScript("boss", entity, difficulty).
local entity, difficulty = ...
difficulty = math.max(1, math.min(3, difficulty or 1))

local WIDTH, HEIGHT = 155, 204
local HEAD = { x = 6, y = 50 }
local CORE = { x = 70, y = 112 }
local TAIL = { x = 30, y = 185 }

local CLOSED, OPENING, OPEN, CLOSING, HURT = 0, 1, 2, 3, 128
local ANIMATION_TICKS = 40
local HURT_TICKS = 6

Bosses = Bosses or {}

-- Fetched again on every use: spawns can move the component arrays.
local function transform() return GetTransform(entity) end
local function velocity() return GetVelocity(entity) end
local function life() return GetLife(entity) end
local function position() return transform().position end
local function setVelocity(x, y)
    local v = velocity()
    v.x = x
    v.y = y
end

local netId = GetNetworkIdentity(entity).netId
local world = GetWorldSize()
local homeX = world.x - WIDTH - 20
local homeY = (world.y - HEIGHT) / 2

local function at(anchor)
    local p = position()
    return p.x + anchor.x, p.y + anchor.y
end

local function fire(kind, x, y, angle, speed)
    return SpawnProjectile(kind, x, y, math.cos(angle) * speed, math.sin(angle) * speed)
end

local function randomPlayer()
    local players = GetPlayerPositions()
    if #players == 0 then return nil end
    return players[math.random(#players)]
end

local function angleTo(x, y, target)
    if target == nil then return math.pi end
    return math.atan(target.y - y, target.x - x)
end

local function phaseOf()
    local ratio = life().currentLife / life().maxLife
    if ratio > 2 / 3 then return 1 elseif ratio > 1 / 3 then return 2 end
    return 3
end

local function hover(state, amplitude)
    local targetY = homeY + math.sin(state.clock / 70) * amplitude
    local p = position()
    setVelocity((homeX - p.x) * 0.05, (targetY - p.y) * 0.05)
end

-- Each attack: called every tick with t = ticks since it started; returns true when done.
local attacks = {}

function attacks.fan(state, t)
    local volleys = 2 + difficulty
    local gap = 34 - difficulty * 4
    if t % gap == 0 then
        local count = math.min(11, 3 + state.phase + difficulty)
        local spread = math.rad(14 - difficulty)
        local x, y = at(HEAD)
        local center = angleTo(x, y, randomPlayer())
        local wobble = (t / gap % 2 == 0) and 0 or spread / 2
        for i = 0, count - 1 do
            fire("fireball", x, y, center + wobble + (i - (count - 1) / 2) * spread,
                 2.2 + 0.3 * difficulty)
        end
    end
    return t >= volleys * gap
end

function attacks.open(state, t)
    local window = 230 - 30 * state.phase
    if t == 0 then
        state.animation = OPENING
    elseif t == ANIMATION_TICKS then
        state.animation = OPEN
        SetInvincible(entity, false)
    elseif t == ANIMATION_TICKS + window then
        state.animation = CLOSING
        SetInvincible(entity, true)
    elseif t >= 2 * ANIMATION_TICKS + window then
        state.animation = CLOSED
        return true
    end
    if state.animation ~= OPEN then return false end
    local open = t - ANIMATION_TICKS
    local x, y = at(CORE)
    local aimedGap = 32 - difficulty * 4 - state.phase * 3
    if open % aimedGap == 0 then
        local angle = angleTo(x, y, randomPlayer())
        fire("orb", x, y, angle, 2.8 + 0.4 * difficulty)
        if state.phase >= 2 then
            fire("orb", x, y, angle - 0.25, 2.6 + 0.4 * difficulty)
            fire("orb", x, y, angle + 0.25, 2.6 + 0.4 * difficulty)
        end
    end
    if state.phase == 3 and open % (10 - difficulty) == 0 then
        state.spiral = (state.spiral or 0) + 0.45
        fire("orb", x, y, math.pi + math.sin(state.spiral) * 1.3, 2.0 + 0.2 * difficulty)
    end
    return false
end

function attacks.spinners(state, t)
    local count = 2 + state.phase + difficulty
    local gap = 22 - difficulty * 2
    if t % gap == 0 and t < count * gap then
        local x, y = at(TAIL)
        local spinner = SpawnProjectile("spinner", x, y - (t / gap % 2) * 60,
                                        -1.8 - 0.3 * difficulty, 0)
        if spinner ~= nil then
            AddScript(spinner, Script.new("boss_spinner"))
        end
    end
    return t >= count * gap + 30
end

function attacks.summon(state, t)
    if t == 0 then
        local x, y = position().x, position().y
        SpawnEnemy("enemy", x + 40, math.max(10, y - 40))
        SpawnEnemy("enemy", x + 40, math.min(world.y - 46, y + HEIGHT + 4))
    end
    return t >= 40
end

function attacks.charge(state, t)
    local windup = 50
    if t < windup then
        setVelocity((t % 4 < 2) and 2 or -2, 0)
        return false
    end
    if not state.returning then
        setVelocity(-5 - difficulty, 0)
        if position().x <= 180 then
            state.returning = true
            local x, y = at(CORE)
            local count = 8 + 2 * difficulty
            for i = 0, count - 1 do
                fire("fireball", x, y, i * 2 * math.pi / count, 2.2)
            end
        end
        return false
    end
    setVelocity(2.5, (homeY - position().y) * 0.03)
    if position().x >= homeX then
        state.returning = false
        return true
    end
    return false
end

function attacks.rest(state, t)
    return t >= 50 - 10 * difficulty
end

local cycles = {
    { "fan", "rest", "open", "rest", "spinners", "rest", "open", "rest" },
    { "summon", "fan", "rest", "open", "spinners", "rest", "fan", "open", "rest" },
    { "charge", "rest", "open", "fan", "spinners", "open", "rest" },
}

local state = Bosses[entity]
if state == nil or state.netId ~= netId then
    state = { netId = netId, mode = "enter", clock = 0, phase = 1, step = 0, t = 0,
              animation = CLOSED, hurt = 0, lastLife = life().currentLife }
    Bosses[entity] = state
    SetInvincible(entity, true)
    -- Tougher with more players: +60% life per extra ship.
    local players = math.max(1, #GetPlayerPositions())
    local l = life()
    l.maxLife = math.floor(l.maxLife * (1 + 0.6 * (players - 1)))
    l.currentLife = l.maxLife
    state.lastLife = l.currentLife
end
state.clock = state.clock + 1

local currentLife = life().currentLife
if currentLife < state.lastLife then
    state.hurt = HURT_TICKS
elseif state.hurt > 0 then
    state.hurt = state.hurt - 1
end
state.lastLife = currentLife

if state.mode == "enter" then
    setVelocity(-1.2, (homeY - position().y) * 0.05)
    if position().x <= homeX then
        state.mode = "fight"
    end
else
    local phase = phaseOf()
    if phase ~= state.phase and state.animation == CLOSED then
        state.phase = phase
        state.step = 0
        state.t = 0
        local x, y = at(CORE)
        for i = 0, 15 do
            fire("fireball", x, y, i * math.pi / 8, 2.5)
        end
    end
    local cycle = cycles[state.phase]
    local name = cycle[state.step % #cycle + 1]
    if name ~= "charge" then
        hover(state, 30 + 25 * state.phase)
    end
    if attacks[name](state, state.t) then
        state.step = state.step + 1
        state.t = 0
    else
        state.t = state.t + 1
    end
end

SetNetState(entity, state.animation + (state.hurt > 0 and HURT or 0))
```

---

## 6. Client

### Textures and clips (`GameClient`)

Load `boss.gif`, `explosions.gif`, `effects.gif` in the constructor and build one
`std::shared_ptr<const AnimationSet>` per kind from the rects in section 2 (helper functions
in an anonymous namespace: `bossAnimations()`, `orbAnimations()`, `spinnerAnimations()`,
`explosionAnimations()`, `bigExplosionAnimations()`). `AnimationClip` has a constructor
taking `std::vector<sf::IntRect>`, which handles the irregular frame positions.

`GameClient::spawn` per type (z-index in parentheses):

| Type | Components |
|---|---|
| `Boss` | `Sprite(boss, z 1)`, `Animation(boss set, "idle")`, `BossVisual{}` |
| `BossFireball` | `Sprite(boss, 544, 2000, 16, 15, z 2)` (static) |
| `BossOrb` / `BossSpinner` | `Sprite(boss, z 2)` + `Animation(…, "spin")` |
| `Explosion` / `BigExplosion` | `Sprite(explosions, z 5)` + `Animation(…, "blast")`, and play the existing `CMN.BD_00013.wav` pitched down as a boom (volume 30 / 45, pitch 0.7 / 0.45) |
| `Enemy` (existing) | add `HitFlash{}` |

### Carrying state and health

- `Sample` gains `std::uint8_t state, health`. `applySnapshot` stores them with each position.
- In `updateRemotes`, after moving/spawning a remote, call `applyState(entity, samples.front())`.
  This copies `state` into `BossVisual` (if present) and calls `HitFlash::onHealth(health)`
  (if present). (Careful: the existing structured bindings `auto const &[t0, p0] = samples[0]`
  break when `Sample` grows; use member access.)
- Track the highest `health` among `Boss` remotes and call `updateBossBar(optional<uint8_t>)`.

### Health bar

`_bossBar` is an optional client-only entity: `Sprite(effects, 1, 41, 48, 4, z 100)` at
`((800 - 300) / 2, 8)`, with `Transform::scale = {300 · health / 100 / 48, 2}`. Created when
a boss with health > 0 is visible, killed when none is. Also killed in `resetWorld()`.

### Components and systems (register both components in client `Main.cpp`)

```cpp
struct BossVisual { std::uint8_t state = 0; };   // last net::BossState received
```

`BossAnimationSystem` (Update stage): for each entity with `BossVisual` + `Animation` +
`Sprite`, it plays the clip for `state & BossAnimationMask`
(`Opening→"open"`, `Open→"openIdle"`, `Closing→"close"`, else `"idle"`), using
`AnimationSystem::play` (no restart if already playing). It sets `sprite.visible` to blink
every 40 ms while `state & BossHurt`. Return clip names as `std::string`, not `char const *`.

```cpp
struct HitFlash {
    std::uint8_t lastHealth = 0;
    bool flashing = false;
    sf::Clock since;                     // needs <SFML/System/Time.hpp> for restart()
    void onHealth(std::uint8_t health) { // flash when health drops
        if (lastHealth != 0 && health < lastHealth) { flashing = true; since.restart(); }
        lastHealth = health;
    }
};
```

`HitFlashSystem`: blinks the sprite every 40 ms for 160 ms after a hit, then leaves it visible.
It gives regular enemies (3 life) visible hit feedback.

---

## 7. Related fix: enemy hitboxes

Players reported "collisions sometimes don't work". Instrumented testing showed the server
never missed a collision. What they saw came from a mismatch between hitboxes and art, plus
missing feedback:
- `enemy.json` / `miniboss.json` hitbox `36×36` → `{ "size": [22, 25], "offset": [5, 6] }`
  (visible art in each 33×36 frame of `enemy.gif` is x 5–26, y 6–30).
- Enemy hit blink (`HitFlash`, above) and spinner life 2 → 1.

---

## 8. Documentation to update

- `docs/network.md`: snapshot entity layout (+`state`, `health`), entity types 5–10, boss
  state bits.
- `docs/scenes.md`: `waves` options (`components`, `afterClear`, `delay`), the boss prefab in
  the R-Type section, a "Boss" subsection summarising the behaviour.
- `docs/scripting.md`: an "R-Type server" table with the new Lua functions and the
  "every `*.lua` is loaded by stem name" rule.

---

## 9. How it was verified

There are no unit tests in the repo, so testing used a headless **Python UDP bot**
(little-endian protocol: header `<HBB` magic `0x5254`, version, type). It connects, creates a
room (`RoomCreate` max 4), sends `Ready`, then sends `Input` every 1/60 s, toggling Shoot
(one missile per press) and steering toward a target y. It decodes snapshots
(`<IBffBB` per entity, 15 bytes after the 14-byte header) and prints scene changes and boss
x/y/state/health.

Run the server from a scratch copy of `assets/` (never edit the real ones for testing) with:
- `level1.json` reduced to the boss wave only (`"at": 30`, no `afterClear`) to skip to the fight;
- player `Life` set very high so the bot survives;
- a high boss `Life` (e.g. 400, `boss_hard`) to see every attack, or a low one (45) to
  reach phase 3 and death quickly.

What to check:
- the sequence entering → `state` 1 → 2 (health only drops in state 2, with bit 7 set
  on hits) → 3 → 0;
- spinners appear, and the charge moves x from 625 to ≈197 and back;
- after death, `Explosion`/`BigExplosion` entities appear, then `level2` about 2.5 s later;
- no `[ScriptManager]` Lua errors in the server log;
- collision check: in every snapshot, no player missile hitbox overlaps an enemy or enemy
  projectile hitbox. A snapshot is taken after the collision step, so any overlap there is a
  missed collision (except an enemy spawned that very tick at x = 800);
- maximum entity count per snapshot (≤ 92).

The sprite rects were verified by cropping every frame with PIL into a contact sheet and
checking it visually.
