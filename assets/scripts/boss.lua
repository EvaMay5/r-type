-- Level 2 boss AI, run every tick by the server. The creature grows out of the bottom edge of
-- the screen: its sprite is cut at the base, so it stays rooted there (slightly sunk below the
-- edge) instead of floating mid-screen. It bursts out of the ground, breathes, and fires from
-- its eye.
local entity = ...

local MISSILE_PREFAB = "bossMissile"
local MISSILE_SPEED = 2.5
local MISSILE_W = 18
local MISSILE_H = 16
local COOLDOWN = 150
local ENRAGED_COOLDOWN = 100

-- Eye position inside the (scaled) sprite, where missiles come from.
local EYE = { x = 97, y = 17 }
-- How far below the screen edge the base sits, and how much deeper it sinks when breathing.
local SINK = 4
local BREATH_DEPTH = 6
local BREATH_PERIOD = 90
local MARGIN_RIGHT = 10
local EMERGE_SPEED = 1.1
local TREMOR_TICKS = 45

Bosses = Bosses or {}

local netId = GetNetworkIdentity(entity).netId
local state = Bosses[entity]

-- Fetched again on every use: Instantiate can move the component arrays. Reading
-- `.position` yields a copy, so moving means assigning a whole new vector back.
local function position()
    return GetTransform(entity).position
end

local function moveTo(x, y)
    GetTransform(entity).position = Vector2.new(x, y)
end

local function size()
    return GetHitBox(entity).size
end

local function eye()
    local p = position()
    return p.x + EYE.x, p.y + EYE.y
end

local function fire(angle, speed)
    local x, y = eye()
    local missile = Instantiate(MISSILE_PREFAB, x - MISSILE_W / 2, y - MISSILE_H / 2)
    if missile then
        local velocity = GetVelocity(missile)
        velocity.x = math.cos(angle) * speed
        velocity.y = math.sin(angle) * speed
    end
end

local function aimAngle()
    local x, y = eye()
    local best, bestDist = nil, math.huge
    for _, p in ipairs(GetPlayerCenters()) do
        local dx, dy = p.x - x, p.y - y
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

-- Fans out over the left half-circle (up through left to down): shooting right or into the
-- ground would only hit the screen edge.
local function halfRing(count, offset, speed)
    for i = 0, count - 1 do
        fire(math.pi / 2 + offset + math.pi * (i + 0.5) / count, speed)
    end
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
            local count = enraged() and 9 or 7
            local offset = (t / 40 % 2) * math.pi / (2 * count)
            halfRing(count, offset, MISSILE_SPEED * 0.8)
        end,
    },
}

local world = GetWorldSize()

if state == nil or state.netId ~= netId then
    local s = size()
    state = {
        netId = netId,
        mode = "emerge",
        clock = 0,
        tremor = 0,
        wasEnraged = false,
        pattern = 1,
        timer = 0,
        rest = 40,
        homeX = world.x - s.x - MARGIN_RIGHT,
        homeY = world.y - s.y + SINK,
    }
    Bosses[entity] = state
    -- Tougher with more players: +50% life per extra ship.
    local players = math.max(1, #GetPlayerCenters())
    local life = GetLife(entity)
    life.maxLife = math.floor(life.maxLife * (1 + 0.5 * (players - 1)))
    life.currentLife = life.maxLife
    -- Starts fully underground and cannot be hurt until it has emerged.
    moveTo(state.homeX, world.y)
    SetInvincible(entity, true)
end
state.clock = state.clock + 1

local p = position()

-- Emerging: rises out of the ground, shaking, then roars with a burst.
if state.mode == "emerge" then
    local y = math.max(state.homeY, p.y - EMERGE_SPEED)
    if y > state.homeY then
        moveTo(state.homeX + ((state.clock % 4 < 2) and 1 or -1), y)
    else
        moveTo(state.homeX, y)
        state.mode = "fight"
        SetInvincible(entity, false)
        halfRing(10, 0, MISSILE_SPEED * 0.7)
    end
    return
end

-- Rooted at the bottom edge: breathes by sinking a little, never rising above its base.
local breath = (1 - math.cos(state.clock * 2 * math.pi / BREATH_PERIOD)) / 2
local restY = state.homeY + breath * BREATH_DEPTH

-- Becoming enraged: the ground shakes and it lashes out at once.
if not state.wasEnraged and enraged() then
    state.wasEnraged = true
    state.tremor = TREMOR_TICKS
    halfRing(12, 0, MISSILE_SPEED)
end
if state.tremor > 0 then
    state.tremor = state.tremor - 1
    moveTo(state.homeX + ((state.tremor % 4 < 2) and 2 or -2),
           restY + ((state.tremor % 6 < 3) and 1 or 0))
    return
end
moveTo(state.homeX, restY)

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
