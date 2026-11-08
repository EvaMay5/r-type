-- Homing pod launched by the warship: steers toward the nearest ship for a while, then flies
-- straight. Its heading stays within 45 degrees of due left (the sprite has 5 headings).
local entity = ...

local SPEED = 2.1
local TURN = 0.035
local HOMING_TICKS = 150
local MAX_TILT = math.pi / 4
local STEP = math.pi / 8
local CENTER = { x = 13.5, y = 12 }

WarshipPods = WarshipPods or {}

local netId = GetNetworkIdentity(entity).netId
local state = WarshipPods[entity]

-- Entity indices are recycled: the netId tells a new pod from an old one.
if state == nil or state.netId ~= netId then
    local v = GetVelocity(entity)
    -- tilt: angle below due left (positive = down-left, negative = up-left).
    local tilt = math.atan(v.y, -v.x)
    state = { netId = netId, t = 0, tilt = math.max(-MAX_TILT, math.min(MAX_TILT, tilt)) }
    WarshipPods[entity] = state
end
state.t = state.t + 1

if state.t <= HOMING_TICKS then
    local p = GetTransform(entity).position
    local x, y = p.x + CENTER.x, p.y + CENTER.y
    local best, bestDist = nil, math.huge
    for _, c in ipairs(GetPlayerCenters()) do
        local d = (c.x - x) ^ 2 + (c.y - y) ^ 2
        if d < bestDist then best, bestDist = c, d end
    end
    if best ~= nil then
        local wanted = math.atan(best.y - y, x - best.x)
        wanted = math.max(-MAX_TILT, math.min(MAX_TILT, wanted))
        state.tilt = state.tilt + math.max(-TURN, math.min(TURN, wanted - state.tilt))
    end
end

local v = GetVelocity(entity)
v.x = -math.cos(state.tilt) * SPEED
v.y = math.sin(state.tilt) * SPEED
SetNetState(entity, 2 - math.floor(state.tilt / STEP + 0.5))
