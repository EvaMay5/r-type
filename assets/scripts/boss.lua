-- Boss AI, run every tick (60 per second) by the server: RunScript("boss", entity, difficulty).
--
-- The boss is armoured while its chest is closed: shots are absorbed. It only takes damage
-- while the creature inside is out (state OPEN), so players have to dodge its attacks and
-- strike during those windows. Below 2/3 and 1/3 of its life it enters a harder phase.
--
-- Positions are the top-left corner of the 155x204 sprite; the world is 800x450.

local entity, difficulty = ...
difficulty = math.max(1, math.min(3, difficulty or 1))

local WIDTH, HEIGHT = 155, 204
local HEAD = { x = 6, y = 50 }    -- the beak, fires fireball fans
local CORE = { x = 70, y = 112 }  -- the creature in the chest, fires aimed orbs
local TAIL = { x = 30, y = 185 }  -- releases the spinners

local CLOSED, OPENING, OPEN, CLOSING, HURT = 0, 1, 2, 3, 128
local ANIMATION_TICKS = 40        -- opening / closing, matches the client animation
local HURT_TICKS = 6

Bosses = Bosses or {}

-- Components are fetched again on every use: spawning projectiles can move the component
-- arrays, which would leave a reference kept from before pointing to stale memory.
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

---------------------------------------------------------------- helpers

local function at(anchor)
    local p = position()
    return p.x + anchor.x, p.y + anchor.y
end

local function fire(kind, x, y, angle, speed)
    return SpawnProjectile(kind, x, y, math.cos(angle) * speed, math.sin(angle) * speed)
end

local function randomPlayer()
    local players = GetPlayerPositions()
    if #players == 0 then
        return nil
    end
    return players[math.random(#players)]
end

local function angleTo(x, y, target)
    if target == nil then
        return math.pi
    end
    return math.atan(target.y - y, target.x - x)
end

local function phaseOf()
    local ratio = life().currentLife / life().maxLife
    if ratio > 2 / 3 then
        return 1
    elseif ratio > 1 / 3 then
        return 2
    end
    return 3
end

-- Drift back home with a slow vertical sway.
local function hover(state, amplitude)
    local targetY = homeY + math.sin(state.clock / 70) * amplitude
    local p = position()
    setVelocity((homeX - p.x) * 0.05, (targetY - p.y) * 0.05)
end

---------------------------------------------------------------- attacks
-- Each attack is called every tick with t = ticks since it started, returns true when done.

local attacks = {}

-- Fans of fireballs from the beak, aimed at the players' side.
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
            local angle = center + wobble + (i - (count - 1) / 2) * spread
            fire("fireball", x, y, angle, 2.2 + 0.3 * difficulty)
        end
    end
    return t >= volleys * gap
end

-- Opens the chest: vulnerable, the creature shoots aimed orbs (and spirals in phase 3).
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
    if state.animation ~= OPEN then
        return false
    end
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

-- Spinners released by the tail, they weave towards the players.
function attacks.spinners(state, t)
    local count = 2 + state.phase + difficulty
    local gap = 22 - difficulty * 2
    if t % gap == 0 and t < count * gap then
        local x, y = at(TAIL)
        local spinner = SpawnProjectile("spinner", x, y - (t / gap % 2) * 60, -1.8 - 0.3 * difficulty, 0)
        if spinner ~= nil then
            AddScript(spinner, Script.new("boss_spinner"))
        end
    end
    return t >= count * gap + 30
end

-- Calls two minions to the fight.
function attacks.summon(state, t)
    if t == 0 then
        local x, y = position().x, position().y
        SpawnEnemy("enemy", x + 40, math.max(10, y - 40))
        SpawnEnemy("enemy", x + 40, math.min(world.y - 46, y + HEIGHT + 4))
    end
    return t >= 40
end

-- Shakes, then rams across the screen and leaves a ring of fireballs on its way back.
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

-- Short pause between two attacks.
function attacks.rest(state, t)
    return t >= 50 - 10 * difficulty
end

local cycles = {
    { "fan", "rest", "open", "rest", "spinners", "rest", "open", "rest" },
    { "summon", "fan", "rest", "open", "spinners", "rest", "fan", "open", "rest" },
    { "charge", "rest", "open", "fan", "spinners", "open", "rest" },
}

---------------------------------------------------------------- state machine

local state = Bosses[entity]
if state == nil or state.netId ~= netId then
    state = {
        netId = netId,
        mode = "enter",
        clock = 0,
        phase = 1,
        step = 0,
        t = 0,
        animation = CLOSED,
        hurt = 0,
        lastLife = life().currentLife,
    }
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
        -- New phase: start its cycle with a burst of fireballs to announce it.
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
