-- Seeker: an armoured eye that homes on the nearest ship with a limited turn rate, then
-- gives up and keeps its heading.
local entity = ...

local SPEED = 2.1
local TURN = 0.035
local HOMING_TICKS = 330

Seekers = Seekers or {}

local velocity = GetVelocity(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Seekers[entity]

if state == nil or state.netId ~= netId then
    state = { netId = netId, t = 0, angle = math.pi }
    Seekers[entity] = state
end
state.t = state.t + 1

local function center()
    local position, box = GetTransform(entity).position, GetHitBox(entity)
    return position.x + box.offset.x + box.size.x / 2, position.y + box.offset.y + box.size.y / 2
end

local function nearestPlayer(x, y)
    local best, bestDist = nil, math.huge
    for _, p in ipairs(GetPlayerCenters()) do
        local d = (p.x - x) ^ 2 + (p.y - y) ^ 2
        if d < bestDist then best, bestDist = p, d end
    end
    return best
end

if state.t <= HOMING_TICKS then
    local x, y = center()
    local target = nearestPlayer(x, y)
    if target ~= nil then
        local wanted = math.atan(target.y - y, target.x - x)
        -- Signed shortest difference, in [-pi, pi].
        local diff = (wanted - state.angle + math.pi) % (2 * math.pi) - math.pi
        state.angle = state.angle + math.max(-TURN, math.min(TURN, diff))
    end
end
velocity.x = math.cos(state.angle) * SPEED
velocity.y = math.sin(state.angle) * SPEED
