-- Level 3 boss AI, run every tick by the server: a mechanical warship that holds the right side
-- of the screen and shadows the ships vertically. It alternates aimed rocket bursts from its
-- upper cannon, horizontal barrages from its lower cannons, homing pods from its back, and a
-- plasma spiral from its core (the core lights up first, as a warning). Below half life it
-- becomes enraged: faster volleys, more projectiles and a wider sway.
local entity = ...

local WIDTH, HEIGHT = 176, 144
-- Anchors inside the sprite (it faces left).
local CANNON = { x = 8, y = 38 }
local LOW_CANNONS = { { x = 34, y = 104 }, { x = 56, y = 128 } }
local CORE = { x = 89, y = 36 }
local LAUNCHERS = { { x = 150, y = 22 }, { x = 132, y = 86 } }

local DIM, LIT = 0, 1
local MARGIN_RIGHT = 16
local MARGIN_Y = 8
local ENTER_SPEED = 1.3
local FOLLOW = 0.02
local MAX_SPEED_Y = 0.8
local ROCKET_SPEED = 3.0
local ROCKET_DIRECTIONS = 16
local MISSILE_SPEED = 3.6
local PLASMA_SPEED = 1.9
local POD_SPEED = 2.1
local WARNING_TICKS = 45
local SHAKE_TICKS = 40

Warships = Warships or {}

local netId = GetNetworkIdentity(entity).netId
local world = GetWorldSize()
local homeX = world.x - WIDTH - MARGIN_RIGHT
local minY, maxY = MARGIN_Y, world.y - HEIGHT - MARGIN_Y

-- Fetched again on every use: spawns can move the component arrays.
local function position() return GetTransform(entity).position end
local function life() return GetLife(entity) end
local function setVelocity(x, y)
    local v = GetVelocity(entity)
    v.x = x
    v.y = y
end

local function at(anchor)
    local p = position()
    return p.x + anchor.x, p.y + anchor.y
end

local function nearestPlayer(x, y)
    local best, bestDist = nil, math.huge
    for _, p in ipairs(GetPlayerCenters()) do
        local d = (p.x - x) ^ 2 + (p.y - y) ^ 2
        if d < bestDist then best, bestDist = p, d end
    end
    return best
end

local function aim(x, y)
    local target = nearestPlayer(x, y)
    if target == nil then return math.pi end
    return math.atan(target.y - y, target.x - x)
end

local function fire(kind, x, y, angle, speed)
    return SpawnProjectile(kind, x, y, math.cos(angle) * speed, math.sin(angle) * speed)
end

local function enraged(state) return state.phase == 2 end

local function ring(count, speed, offset)
    local x, y = at(CORE)
    for i = 0, count - 1 do
        fire("plasma", x, y, (offset or 0) + i * 2 * math.pi / count, speed)
    end
end

-- Vertical shadowing of the ships, kept on screen; sways around them when enraged.
local function hover(state)
    local p = position()
    local target = nearestPlayer(p.x, p.y + HEIGHT / 2)
    local wanted = target and (target.y - HEIGHT / 2) or (world.y - HEIGHT) / 2
    if enraged(state) then
        wanted = wanted + math.sin(state.clock / 45) * 70
    end
    wanted = math.max(minY, math.min(maxY, wanted))
    local limit = MAX_SPEED_Y * (enraged(state) and 1.6 or 1)
    setVelocity((homeX - p.x) * 0.05,
                math.max(-limit, math.min(limit, (wanted - p.y) * FOLLOW)))
end

-- Each attack: called every tick with t = ticks since it started; returns true when done.
local attacks = {}

function attacks.rockets(state, t)
    local shots = enraged(state) and 7 or 5
    local gap = enraged(state) and 8 or 11
    if t % gap == 0 and t < shots * gap then
        local x, y = at(CANNON)
        local angle = aim(x, y)
        local rocket = fire("rocket", x, y, angle, ROCKET_SPEED)
        if rocket ~= nil then
            SetNetState(rocket, math.floor(angle / (2 * math.pi) * ROCKET_DIRECTIONS + 0.5)
                                    % ROCKET_DIRECTIONS)
        end
    end
    return t >= shots * gap + 20
end

-- A wall of horizontal missiles from the two lower cannons, alternating; the ship keeps
-- moving, so the wall has gaps to slip through.
function attacks.barrage(state, t)
    local duration = enraged(state) and 90 or 66
    local gap = enraged(state) and 5 or 6
    if t % gap == 0 and t < duration then
        local cannon = LOW_CANNONS[math.floor(t / gap) % #LOW_CANNONS + 1]
        local x, y = at(cannon)
        SpawnEnemyMissile(x - 16, y - 2, -MISSILE_SPEED, 0)
    end
    return t >= duration + 20
end

function attacks.pods(state, t)
    local count = enraged(state) and 4 or 2
    local gap = 28
    if t % gap == 0 and t < count * gap then
        local index = math.floor(t / gap) % #LAUNCHERS + 1
        local x, y = at(LAUNCHERS[index])
        -- Upper launcher throws its pod up-left, lower one down-left; they then home in.
        local tilt = (index == 1) and -math.pi / 4 or math.pi / 4
        local pod = SpawnProjectile("pod", x, y, -math.cos(tilt) * POD_SPEED,
                                    math.sin(tilt) * POD_SPEED)
        if pod ~= nil then
            AddScript(pod, Script.new("warshipPod"))
        end
    end
    return t >= count * gap + 30
end

-- The core lights up as a warning, then spins out a plasma spiral.
function attacks.core(state, t)
    local duration = enraged(state) and 150 or 110
    local gap = enraged(state) and 5 or 7
    local arms = enraged(state) and 3 or 2
    if t == 0 then
        state.core = LIT
        state.spin = math.random() * 2 * math.pi
        state.spinDirection = (math.random(2) == 1) and 1 or -1
    end
    if t >= WARNING_TICKS and t < WARNING_TICKS + duration and t % gap == 0 then
        state.spin = state.spin + 0.23 * state.spinDirection
        ring(arms, PLASMA_SPEED, state.spin)
    end
    if t >= WARNING_TICKS + duration then
        state.core = DIM
        return true
    end
    return false
end

function attacks.rest(state, t)
    return t >= (enraged(state) and 45 or 75)
end

local cycles = {
    { "rockets", "rest", "pods", "rest", "barrage", "rest", "core", "rest" },
    { "core", "rockets", "pods", "rest", "barrage", "pods", "rockets", "rest", "core", "rest" },
}

local state = Warships[entity]
if state == nil or state.netId ~= netId then
    state = { netId = netId, mode = "enter", clock = 0, phase = 1, step = 0, t = 0,
              core = DIM, shake = 0 }
    Warships[entity] = state
    -- Cannot be hurt while it is still sliding in from the edge.
    SetInvincible(entity, true)
    -- Tougher with more players: +50% life per extra ship.
    local players = math.max(1, #GetPlayerCenters())
    local l = life()
    l.maxLife = math.floor(l.maxLife * (1 + 0.5 * (players - 1)))
    l.currentLife = l.maxLife
end
state.clock = state.clock + 1

if state.mode == "enter" then
    local p = position()
    setVelocity(-ENTER_SPEED, (math.max(minY, math.min(maxY, (world.y - HEIGHT) / 2)) - p.y) * 0.05)
    if p.x <= homeX then
        state.mode = "fight"
        SetInvincible(entity, false)
    end
    SetNetState(entity, DIM)
    return
end

-- Becoming enraged: it shudders with its core blazing, then lashes out with a plasma ring.
if state.phase == 1 and life().currentLife * 2 <= life().maxLife then
    state.phase = 2
    state.step = 0
    state.t = 0
    state.core = LIT
    state.shake = SHAKE_TICKS
end
if state.shake > 0 then
    state.shake = state.shake - 1
    local p = position()
    setVelocity((homeX - p.x) * 0.05 + ((state.shake % 4 < 2) and 1.5 or -1.5), 0)
    if state.shake == 0 then
        ring(16, PLASMA_SPEED * 1.2)
        ring(16, PLASMA_SPEED * 0.9, math.pi / 16)
        state.core = DIM
    end
    SetNetState(entity, state.core)
    return
end

hover(state)
local cycle = cycles[state.phase]
local name = cycle[state.step % #cycle + 1]
if attacks[name](state, state.t) then
    state.step = state.step + 1
    state.t = 0
else
    state.t = state.t + 1
end
SetNetState(entity, state.core)
