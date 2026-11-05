local entity = ...

local BURST_SIZE = 3
local BURST_GAP = 8
local COOLDOWN = 240
local FIRST_SHOT = 30
local MISSILE_SPEED = -3

Shooters = Shooters or {}

local transform = GetTransform(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Shooters[entity]

if state == nil or state.netId ~= netId then
    state = { netId = netId, wait = FIRST_SHOT, left = 0 }
    Shooters[entity] = state
end

state.wait = state.wait - 1
if state.wait > 0 then
    return
end

if state.left == 0 then
    state.left = BURST_SIZE
end
SpawnEnemyMissile(transform.position.x - 16, transform.position.y + 16, MISSILE_SPEED, 0)
state.left = state.left - 1
state.wait = state.left > 0 and BURST_GAP or COOLDOWN
