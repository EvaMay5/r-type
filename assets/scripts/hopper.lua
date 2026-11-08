-- Hopper: a robot jumping along the floor toward the ships. After landing it crouches, then
-- stands up and fires a spread of plasma at the nearest ship.
local entity = ...

local FLOOR_MARGIN = 2
local GRAVITY = 0.11
local JUMP_SPEED = { 3.6, 4.8 }
local MAX_SPEED_X = 1.8
local CROUCH_TICKS = 16
local STAND_TICKS = 50
local FIRE_AT = 14
local SPREAD = 0.28
local PLASMA_SPEED = 2.3

-- net::HopperState, + 3 when facing right.
local STAND, CROUCH, JUMP = 0, 1, 2

Hoppers = Hoppers or {}

local netId = GetNetworkIdentity(entity).netId
local world = GetWorldSize()
local state = Hoppers[entity]

local function position() return GetTransform(entity).position end

local function center()
    local p, box = position(), GetHitBox(entity)
    return p.x + box.offset.x + box.size.x / 2, p.y + box.offset.y + box.size.y / 2
end

local function nearestPlayer(x, y)
    local best, bestDist = nil, math.huge
    for _, p in ipairs(GetPlayerCenters()) do
        local d = (p.x - x) ^ 2 + (p.y - y) ^ 2
        if d < bestDist then best, bestDist = p, d end
    end
    return best
end

if state == nil or state.netId ~= netId then
    local box = GetHitBox(entity)
    state = { netId = netId, mode = "crouch", t = 0, facing = -1,
              floorY = world.y - FLOOR_MARGIN - box.offset.y - box.size.y }
    Hoppers[entity] = state
    position().y = state.floorY
end
state.t = state.t + 1

local x, y = center()
local target = nearestPlayer(x, y)
local velocity = GetVelocity(entity)

local function pose(p)
    SetNetState(entity, p + (state.facing > 0 and 3 or 0))
end

if state.mode == "jump" then
    velocity.y = velocity.y + GRAVITY
    -- Lands this tick rather than sinking under the floor for one tick.
    if position().y + velocity.y >= state.floorY and velocity.y > 0 then
        position().y = state.floorY
        velocity.x = 0
        velocity.y = 0
        state.mode = "crouch"
        state.t = 0
    end
    pose(JUMP)
    return
end

velocity.x = 0
velocity.y = 0
if target ~= nil then
    state.facing = target.x < x and -1 or 1
end

if state.mode == "crouch" then
    pose(CROUCH)
    if state.t >= CROUCH_TICKS then
        -- Off screen it skips the shooting and jumps right away.
        state.mode = (x < world.x - 20) and "stand" or "launch"
        state.t = 0
    end
    return
end

if state.mode == "stand" then
    pose(STAND)
    if state.t == FIRE_AT and target ~= nil then
        local angle = math.atan(target.y - y, target.x - x)
        for i = -1, 1 do
            local a = angle + i * SPREAD
            SpawnProjectile("plasma", x + state.facing * 10, y - 6,
                            math.cos(a) * PLASMA_SPEED, math.sin(a) * PLASMA_SPEED)
        end
    end
    if state.t >= STAND_TICKS then
        state.mode = "launch"
        state.t = 0
    end
    return
end

-- launch: leap toward the ship, landing roughly under it.
local speedY = JUMP_SPEED[1] + math.random() * (JUMP_SPEED[2] - JUMP_SPEED[1])
local airTicks = 2 * speedY / GRAVITY
local dx = (target ~= nil) and (target.x - x) or -200
velocity.x = math.max(-MAX_SPEED_X, math.min(MAX_SPEED_X, dx / airTicks))
if x > world.x - 40 then
    velocity.x = -MAX_SPEED_X
end
velocity.y = -speedY
state.mode = "jump"
state.t = 0
pose(JUMP)
