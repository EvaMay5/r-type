-- Gunship: a heavy ship that stops near the right edge, follows the ships vertically and
-- alternates plasma fans and rocket bursts, then retreats.
local entity = ...

local ENTER_SPEED = 1.4
local HOME_FROM_RIGHT = 130
local FOLLOW = 0.02
local MAX_SPEED_Y = 1.1
local REST_TICKS = 70
local STAY_TICKS = 1100
local RETREAT_SPEED = 1.6
local PLASMA_SPEED = 2.3
local ROCKET_SPEED = 3.0
local DIRECTIONS = 16
-- Muzzle (the maw), relative to the top-left corner of the scaled sprite.
local MUZZLE = { x = 8, y = 38 }

Gunships = Gunships or {}

local netId = GetNetworkIdentity(entity).netId
local world = GetWorldSize()
local state = Gunships[entity]

local function position() return GetTransform(entity).position end

local function nearestPlayer(x, y)
    local best, bestDist = nil, math.huge
    for _, p in ipairs(GetPlayerCenters()) do
        local d = (p.x - x) ^ 2 + (p.y - y) ^ 2
        if d < bestDist then best, bestDist = p, d end
    end
    return best
end

if state == nil or state.netId ~= netId then
    state = { netId = netId, mode = "enter", t = 0, age = 0, attack = 0 }
    Gunships[entity] = state
    -- Tougher with more players: +50% life per extra ship.
    local players = math.max(1, #GetPlayerCenters())
    local life = GetLife(entity)
    life.maxLife = math.floor(life.maxLife * (1 + 0.5 * (players - 1)))
    life.currentLife = life.maxLife
end
state.t = state.t + 1
state.age = state.age + 1

local p = position()
local mx, my = p.x + MUZZLE.x, p.y + MUZZLE.y
local target = nearestPlayer(mx, my)
local velocity = GetVelocity(entity)
local box = GetHitBox(entity)

-- Vertical follow, kept on screen.
local wantedY = p.y
if target ~= nil then
    wantedY = target.y - MUZZLE.y
end
local minY, maxY = -box.offset.y + 4, world.y - box.offset.y - box.size.y - 4
wantedY = math.max(minY, math.min(maxY, wantedY))
velocity.y = math.max(-MAX_SPEED_Y, math.min(MAX_SPEED_Y, (wantedY - p.y) * FOLLOW))

if state.mode == "enter" then
    velocity.x = -ENTER_SPEED
    if p.x <= world.x - HOME_FROM_RIGHT then
        state.mode = "rest"
        state.t = 0
    end
    return
end

if state.mode == "retreat" then
    velocity.x = RETREAT_SPEED
    return
end

velocity.x = (world.x - HOME_FROM_RIGHT - p.x) * 0.05
local function aim()
    if target == nil then return math.pi end
    return math.atan(target.y - my, target.x - mx)
end

if state.mode == "rest" then
    if state.t >= REST_TICKS then
        if state.age >= STAY_TICKS then
            state.mode = "retreat"
        else
            state.attack = state.attack % 2 + 1
            state.mode = (state.attack == 1) and "fan" or "rockets"
        end
        state.t = 0
    end
    return
end

if state.mode == "fan" then
    if state.t % 30 == 1 then
        local count = (state.t > 30) and 6 or 5
        local base = aim()
        for i = 0, count - 1 do
            local a = base + (i - (count - 1) / 2) * 0.22
            SpawnProjectile("plasma", mx, my, math.cos(a) * PLASMA_SPEED, math.sin(a) * PLASMA_SPEED)
        end
    end
    if state.t >= 61 then
        state.mode = "rest"
        state.t = 0
    end
    return
end

-- rockets: a quick aimed burst.
if state.t % 9 == 1 then
    local a = aim()
    local rocket = SpawnProjectile("rocket", mx, my, math.cos(a) * ROCKET_SPEED,
                                   math.sin(a) * ROCKET_SPEED)
    if rocket ~= nil then
        SetNetState(rocket, math.floor(a / (2 * math.pi) * DIRECTIONS + 0.5) % DIRECTIONS)
    end
end
if state.t >= 37 then
    state.mode = "rest"
    state.t = 0
end
