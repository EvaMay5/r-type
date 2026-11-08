local entity = ...

local MISSILE_PREFAB = "bossMissile"
local MISSILE_SPEED = 2.5
local MISSILE_W = 18
local MISSILE_H = 16
local PLAYER_W = 34
local PLAYER_H = 18
local COOLDOWN = 150
local ENRAGED_COOLDOWN = 100

Bosses = Bosses or {}

local netId = GetNetworkIdentity(entity).netId
local state = Bosses[entity]

-- Fetched again on every use: Instantiate can move the component arrays.
local function center()
    local position, size = GetTransform(entity).position, GetHitBox(entity).size
    return position.x + size.x / 2, position.y + size.y / 2
end

local function fire(angle, speed)
    local x, y = center()
    local missile = Instantiate(MISSILE_PREFAB, x - MISSILE_W / 2, y - MISSILE_H / 2)
    if missile then
        local velocity = GetVelocity(missile)
        velocity.x = math.cos(angle) * speed
        velocity.y = math.sin(angle) * speed
    end
end

local function aimAngle()
    local x, y = center()
    local best, bestDist = nil, math.huge
    for _, p in ipairs(GetPlayerPositions()) do
        local dx, dy = p.x + PLAYER_W / 2 - x, p.y + PLAYER_H / 2 - y
        local dist = dx * dx + dy * dy
        if dist < bestDist then
            best, bestDist = math.atan(dy, dx), dist
        end
    end
    return best or math.pi
end

local function enraged()
    local life = GetLife(entity)
    return life.currentLife * 2 <= life.maxLife
end

local patterns = {
    {
        length = 80,
        fire = function(t)
            local gap = enraged() and 7 or 10
            if t % gap == 0 and t < 6 * gap then
                fire(aimAngle(), MISSILE_SPEED * 1.4)
            end
        end,
    },
    {
        length = 121,
        fire = function(t)
            if t % 60 ~= 0 then
                return
            end
            local count = enraged() and 7 or 5
            local spread = math.rad(50)
            local base = aimAngle()
            for i = 0, count - 1 do
                fire(base - spread / 2 + spread * i / (count - 1), MISSILE_SPEED)
            end
        end,
    },
    {
        length = 81,
        fire = function(t)
            if t % 40 ~= 0 then
                return
            end
            local count = enraged() and 16 or 12
            local offset = (t / 40) * math.pi / count
            for i = 0, count - 1 do
                fire(offset + 2 * math.pi * i / count, MISSILE_SPEED * 0.8)
            end
        end,
    },
}

if state == nil or state.netId ~= netId then
    state = { netId = netId, pattern = 1, timer = 0, rest = 60 }
    Bosses[entity] = state
end

if state.rest > 0 then
    state.rest = state.rest - 1
    return
end

local pattern = patterns[state.pattern]
pattern.fire(state.timer)
state.timer = state.timer + 1
if state.timer >= pattern.length then
    state.timer = 0
    state.pattern = state.pattern % #patterns + 1
    state.rest = enraged() and ENRAGED_COOLDOWN or COOLDOWN
end
