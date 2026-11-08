-- Walker: a mech walking on the floor. It walks toward the ships, stops, aims (its pose follows
-- the aim) and fires rockets at them.
local entity = ...

local FLOOR_MARGIN = 2
local WALK_SPEED = 0.9
local WALK_TICKS = { 90, 160 }
local AIM_TICKS = 60
local SHOTS = { 18, 34 }
local ROCKET_SPEED = 2.8
local DIRECTIONS = 16

-- net::WalkerState
local WALK_LEFT, WALK_RIGHT = 0, 1
local AIM_LEFT, AIM_DIAGONAL_LEFT, AIM_UP_LEFT = 2, 4, 6

Walkers = Walkers or {}

local netId = GetNetworkIdentity(entity).netId
local world = GetWorldSize()
local state = Walkers[entity]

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
    state = { netId = netId, mode = "walk", t = 0, facing = -1,
              walkTicks = math.random(WALK_TICKS[1], WALK_TICKS[2]),
              floorY = world.y - FLOOR_MARGIN - box.offset.y - box.size.y }
    Walkers[entity] = state
end
state.t = state.t + 1
position().y = state.floorY

local x, y = center()
local target = nearestPlayer(x, y)
local velocity = GetVelocity(entity)
velocity.y = 0

if state.mode == "walk" then
    if target ~= nil and math.abs(target.x - x) > 40 then
        state.facing = target.x < x and -1 or 1
    end
    velocity.x = WALK_SPEED * state.facing
    SetNetState(entity, state.facing < 0 and WALK_LEFT or WALK_RIGHT)
    -- Only stops to shoot once on screen.
    if state.t >= state.walkTicks and x < world.x - 20 and x > 20 then
        state.mode = "aim"
        state.t = 0
    end
    return
end

velocity.x = 0
local angle = math.pi
if target ~= nil then
    angle = math.atan(target.y - y, target.x - x)
end
local dx, dy = math.cos(angle), math.sin(angle)
state.facing = dx < 0 and -1 or 1
-- Elevation above the horizon, 0 (level) to pi/2 (straight up).
local elevation = math.atan(-dy, math.abs(dx))
local pose = AIM_LEFT
if elevation > math.rad(65) then
    pose = AIM_UP_LEFT
elseif elevation > math.rad(25) then
    pose = AIM_DIAGONAL_LEFT
end
SetNetState(entity, pose + (state.facing > 0 and 1 or 0))

for _, shot in ipairs(SHOTS) do
    if state.t == shot then
        local muzzleX = x + dx * 14
        local muzzleY = y - 6 + dy * 10
        local rocket = SpawnProjectile("rocket", muzzleX, muzzleY, dx * ROCKET_SPEED,
                                       dy * ROCKET_SPEED)
        if rocket ~= nil then
            local heading = math.floor(angle / (2 * math.pi) * DIRECTIONS + 0.5) % DIRECTIONS
            SetNetState(rocket, heading)
        end
    end
end
if state.t >= AIM_TICKS then
    state.mode = "walk"
    state.t = 0
    state.walkTicks = math.random(WALK_TICKS[1], WALK_TICKS[2])
end
