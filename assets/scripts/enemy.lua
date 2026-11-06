local entity = ...

local BURST_SIZE = 3
local BURST_GAP = 8
local COOLDOWN = 240
local FIRST_SHOT = 30
local MISSILE_SPEED = -3

local ENEMY_SIZE = 36
local MARGIN = 10
local MAX_SPEED = 1.5
local STEERING = 0.03
local SMOOTHING = 0.06
local MIN_TRIP = 40
local MAX_TRIP = 120

Enemies = Enemies or {}

local transform = GetTransform(entity)
local velocity = GetVelocity(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Enemies[entity]

local function pickTarget()
    local maxY = GetWorldSize().y - ENEMY_SIZE - MARGIN
    state.targetY = MARGIN + math.random() * (maxY - MARGIN)
    state.trip = math.random(MIN_TRIP, MAX_TRIP)
end

local function move()
    local dy = state.targetY - transform.position.y
    state.trip = state.trip - 1
    if math.abs(dy) < 4 or state.trip <= 0 then
        pickTarget()
        dy = state.targetY - transform.position.y
    end
    local desired = math.max(-MAX_SPEED, math.min(MAX_SPEED, dy * STEERING))
    velocity.y = velocity.y + (desired - velocity.y) * SMOOTHING
end

local function shoot()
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
end

if state == nil or state.netId ~= netId then
    state = { netId = netId, wait = FIRST_SHOT, left = 0 }
    Enemies[entity] = state
    pickTarget()
end

move()
shoot()
