-- Crescent thrown by the bio-mechanical boss: flies left and weaves vertically.
local entity = ...

local AMPLITUDE = 2.2
local PERIOD = 70

BioBossSpinners = BioBossSpinners or {}

local velocity = GetVelocity(entity)
local netId = GetNetworkIdentity(entity).netId
local state = BioBossSpinners[entity]

-- Entity indices are recycled: the netId tells a new spinner from an old one.
if state == nil or state.netId ~= netId then
    state = { netId = netId, t = (netId % 2) * PERIOD / 2 }
    BioBossSpinners[entity] = state
end

state.t = state.t + 1
velocity.y = math.sin(state.t * 2 * math.pi / PERIOD) * AMPLITUDE
