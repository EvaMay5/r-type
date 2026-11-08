-- Mine: a shell drifting slowly. It arms when a ship comes close (or after a while), then
-- bursts into a ring of plasma.
local entity = ...

local DRIFT = 0.9
local BOB = 0.5
local BOB_PERIOD = 120
local TRIGGER_DISTANCE = 120
local FUSE_TICKS = 300
local ARMED_TICKS = 50
local SHARDS = 8
local SHARD_SPEED = 2.0

-- net::MineState
local CLOSED, ARMED = 0, 1

Mines = Mines or {}

local netId = GetNetworkIdentity(entity).netId
local state = Mines[entity]

if state == nil or state.netId ~= netId then
    state = { netId = netId, t = 0, armedAt = nil }
    Mines[entity] = state
end
state.t = state.t + 1

local function center()
    local p, box = GetTransform(entity).position, GetHitBox(entity)
    return p.x + box.offset.x + box.size.x / 2, p.y + box.offset.y + box.size.y / 2
end

local x, y = center()
local velocity = GetVelocity(entity)

if state.armedAt == nil then
    velocity.x = -DRIFT
    velocity.y = math.sin(state.t * 2 * math.pi / BOB_PERIOD) * BOB
    local onScreen = x < GetWorldSize().x - 30
    local close = false
    for _, p in ipairs(GetPlayerCenters()) do
        if (p.x - x) ^ 2 + (p.y - y) ^ 2 < TRIGGER_DISTANCE ^ 2 then close = true end
    end
    if onScreen and (close or state.t >= FUSE_TICKS) then
        state.armedAt = state.t
    end
    SetNetState(entity, CLOSED)
    return
end

velocity.x = -DRIFT * 0.3
velocity.y = 0
SetNetState(entity, ARMED)
if state.t - state.armedAt < ARMED_TICKS then
    return
end
local offset = math.random() * 2 * math.pi
for i = 0, SHARDS - 1 do
    local angle = offset + i * 2 * math.pi / SHARDS
    SpawnProjectile("plasma", x, y, math.cos(angle) * SHARD_SPEED, math.sin(angle) * SHARD_SPEED)
end
Explode(x, y)
Mines[entity] = nil
Destroy(entity)
