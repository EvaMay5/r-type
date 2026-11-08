-- Spinner projectile released by the boss: flies left while weaving up and down.

local entity = ...

local AMPLITUDE = 2.2
local PERIOD = 70

Spinners = Spinners or {}

local velocity = GetVelocity(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Spinners[entity]

if state == nil or state.netId ~= netId then
    state = { netId = netId, t = (netId % 2) * PERIOD / 2 }
    Spinners[entity] = state
end

state.t = state.t + 1
velocity.y = math.sin(state.t * 2 * math.pi / PERIOD) * AMPLITUDE
