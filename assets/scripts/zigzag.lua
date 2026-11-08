-- Zigzag: a fast bug bouncing diagonally between the top and the bottom of the screen,
-- with a short dash every few seconds.
local entity = ...

local SPEED_X = 2.3
local SPEED_Y = 2.0
local MARGIN = 8
local DASH_EVERY = 100
local DASH_TICKS = 18
local DASH_FACTOR = 1.7

Zigzags = Zigzags or {}

local transform = GetTransform(entity)
local velocity = GetVelocity(entity)
local hitbox = GetHitBox(entity)
local netId = GetNetworkIdentity(entity).netId
local state = Zigzags[entity]

-- Entity indices are recycled: the netId tells a new zigzag from an old one.
if state == nil or state.netId ~= netId then
    state = { netId = netId, t = 0, dirY = (netId % 2 == 0) and 1 or -1 }
    Zigzags[entity] = state
end
state.t = state.t + 1

local top = MARGIN - hitbox.offset.y
local bottom = GetWorldSize().y - MARGIN - hitbox.offset.y - hitbox.size.y
if transform.position.y <= top then
    state.dirY = 1
elseif transform.position.y >= bottom then
    state.dirY = -1
end

local boost = (state.t % DASH_EVERY < DASH_TICKS) and DASH_FACTOR or 1
velocity.x = -SPEED_X * boost
velocity.y = SPEED_Y * state.dirY * boost
