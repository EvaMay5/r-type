local entity = ...

local MARGIN = 10
local AMPLITUDE = 60
local PERIOD = 180

Enemies = Enemies or {}

local transform = GetTransform(entity)
local velocity = GetVelocity(entity)
local hitbox = GetHitBox(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Enemies[entity]

if state == nil or state.netId ~= netId then
    local maxY = GetWorldSize().y - hitbox.size.y - MARGIN
    local baseY = math.max(MARGIN + AMPLITUDE, math.min(maxY - AMPLITUDE, transform.position.y))
    state = { netId = netId, born = GetTick(), baseY = baseY }
    Enemies[entity] = state
end

local age = GetTick() - state.born
velocity.y = 0
transform.position.y = state.baseY + AMPLITUDE * math.sin(age * 2 * math.pi / PERIOD)
