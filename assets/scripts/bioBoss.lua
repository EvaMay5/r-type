-- Bio-mechanical boss AI, run every tick by the server: RunScript("bioBoss", entity, difficulty).
-- Invincible while its chest is closed; only the "open" attack exposes it.
local entity, difficulty = ...
difficulty = math.max(1, math.min(3, difficulty or 1))

local WIDTH, HEIGHT = 155, 204
local HEAD = { x = 6, y = 50 }
local CORE = { x = 70, y = 112 }
local TAIL = { x = 30, y = 185 }

local CLOSED, OPENING, OPEN, CLOSING, HURT = 0, 1, 2, 3, 128
local ANIMATION_TICKS = 40
local HURT_TICKS = 6

BioBosses = BioBosses or {}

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
    local players = GetPlayerCenters()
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
    local volleys = 1 + difficulty
    local gap = 50 - difficulty * 6
    if t % gap == 0 then
        local count = math.min(9, 1 + state.phase + difficulty)
        local spread = math.rad(18 - 2 * difficulty)
        local x, y = at(HEAD)
        local center = angleTo(x, y, randomPlayer())
        local wobble = (t / gap % 2 == 0) and 0 or spread / 2
        for i = 0, count - 1 do
            fire("fireball", x, y, center + wobble + (i - (count - 1) / 2) * spread,
                 1.6 + 0.3 * difficulty)
        end
    end
    return t >= volleys * gap
end

function attacks.open(state, t)
    local window = 280 - 30 * state.phase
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
    local aimedGap = 54 - difficulty * 6 - state.phase * 4
    if open % aimedGap == 0 then
        local angle = angleTo(x, y, randomPlayer())
        fire("orb", x, y, angle, 2.0 + 0.4 * difficulty)
        if state.phase >= 2 then
            fire("orb", x, y, angle - 0.3, 1.8 + 0.4 * difficulty)
            fire("orb", x, y, angle + 0.3, 1.8 + 0.4 * difficulty)
        end
    end
    if state.phase == 3 and open % (20 - 3 * difficulty) == 0 then
        state.spiral = (state.spiral or 0) + 0.45
        fire("orb", x, y, math.pi + math.sin(state.spiral) * 1.3, 1.6 + 0.2 * difficulty)
    end
    return false
end

function attacks.spinners(state, t)
    local count = 1 + state.phase + difficulty
    local gap = 34 - difficulty * 4
    if t % gap == 0 and t < count * gap then
        local x, y = at(TAIL)
        local spinner = SpawnProjectile("spinner", x, y - (t / gap % 2) * 60,
                                        -1.4 - 0.3 * difficulty, 0)
        if spinner ~= nil then
            AddScript(spinner, Script.new("bioBossSpinner"))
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
    local windup = 75
    if t < windup then
        setVelocity((t % 4 < 2) and 2 or -2, 0)
        return false
    end
    if not state.returning then
        setVelocity(-3.5 - difficulty, 0)
        if position().x <= 180 then
            state.returning = true
            local x, y = at(CORE)
            local count = 6 + 2 * difficulty
            for i = 0, count - 1 do
                fire("fireball", x, y, i * 2 * math.pi / count, 1.8)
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
    return t >= 90 - 15 * difficulty
end

local cycles = {
    { "fan", "rest", "open", "rest", "spinners", "rest", "open", "rest" },
    { "summon", "fan", "rest", "open", "spinners", "rest", "fan", "open", "rest" },
    { "charge", "rest", "open", "fan", "spinners", "open", "rest" },
}

local state = BioBosses[entity]
if state == nil or state.netId ~= netId then
    state = { netId = netId, mode = "enter", clock = 0, phase = 1, step = 0, t = 0,
              animation = CLOSED, hurt = 0 }
    BioBosses[entity] = state
    SetInvincible(entity, true)
    -- Tougher with more players: +60% life per extra ship.
    local players = math.max(1, #GetPlayerCenters())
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
    -- A phase change waits for the chest to close, then restarts the cycle with a burst.
    local phase = phaseOf()
    if phase ~= state.phase and state.animation == CLOSED then
        state.phase = phase
        state.step = 0
        state.t = 0
        state.returning = false
        local x, y = at(CORE)
        local count = 4 + 4 * difficulty
        for i = 0, count - 1 do
            fire("fireball", x, y, i * 2 * math.pi / count, 2.0)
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
