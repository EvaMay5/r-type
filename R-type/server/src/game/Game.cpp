/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Game
*/

#include <algorithm>
#include "Game.hpp"
#include "FixedPoint.hpp"
#include "GameConstants.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "HitBox.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Team.hpp"
#include "Invinsible.hpp"
#include "KeepInWindow.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "CollisionEvent.hpp"
#include "DeathEvent.hpp"
#include "Replicated.hpp"
#include "PlayerShip.hpp"
#include "ShipControl.hpp"
#include "Owner.hpp"
#include "Bounty.hpp"

namespace
{
    constexpr int PLAYER_TEAM = 1;
    constexpr int ENEMY_TEAM = 2;
    constexpr float SHOT_SPEED = 20.f;
}

rtype::Game::Game(rengine::Engine &engine) : _engine(engine)
{
    auto &r = _engine.getRegistry();
    auto &bus = _engine.getEventBus();

    r.registerComponent<Replicated>();
    r.registerComponent<PlayerShip>();
    r.registerComponent<ShipControl>();
    r.registerComponent<Owner>();
    r.registerComponent<Bounty>();

    // Deaths are applied at the start of the next update, once per entity,
    // so an entity hit twice in one tick is only destroyed once.
    bus.subscribe<rengine::DeathEvent>([this](rengine::DeathEvent const &e) {
        if (_phase == Phase::Loading || _phase == Phase::Running)
            _dying.insert(e.entity);
    });
    bus.subscribe<rengine::CollisionEvent>([this](rengine::CollisionEvent const &e) {
        auto &owners = _engine.getRegistry().getComponents<Owner>();
        auto &bounties = _engine.getRegistry().getComponents<Bounty>();
        auto credit = [&](std::size_t shot, std::size_t target) {
            if (shot < owners.size() && owners[shot] && target < bounties.size() && bounties[target])
                bounties[target]->lastHitBy = owners[shot]->slot;
        };
        credit(e.e1, e.e2);
        credit(e.e2, e.e1);
    });
    bus.subscribe<FireRequest>([this](FireRequest const &request) {
        if (_phase == Phase::Running)
            spawnShot(request);
    });
}

std::vector<rtnp::GameStartSlot> rtype::Game::prepare(std::vector<std::uint8_t> const &slots)
{
    std::vector<rtnp::GameStartSlot> ships;

    stop();
    _phase = Phase::Loading;
    for (std::uint8_t slot : slots) {
        if (slot >= _players.size())
            continue;
        auto &player = _players[slot].emplace();
        player.slot = slot;
        spawnShip(player, false);
        auto const &replicated = _engine.getRegistry().getComponents<Replicated>()[*player.ship];
        ships.push_back({slot, replicated->netId});
    }
    return ships;
}

void rtype::Game::begin()
{
    if (_phase != Phase::Loading)
        return;
    _phase = Phase::Running;
    _nextWaveTick = _tick + FIRST_WAVE_DELAY;
    for (auto const &player : _players) {
        if (player)
            sendStatus(*player);
    }
}

void rtype::Game::stop()
{
    auto &r = _engine.getRegistry();
    auto const &replicated = r.getComponents<Replicated>();

    for (std::size_t i = 0; i < replicated.size(); ++i) {
        if (replicated[i])
            r.killEntity(r.entityFromIndex(i));
    }
    _players = {};
    _dying.clear();
    _result.reset();
    _phase = Phase::Idle;
    _nextNetId = 1;
    _wave = 0;
}

bool rtype::Game::pushInput(std::uint8_t slot, rtnp::PlayerInput const &input)
{
    if (slot >= _players.size() || !_players[slot])
        return true;
    Player &player = *_players[slot];

    // Oldest first, keeping only inputs newer than what is applied or buffered.
    for (auto it = input.inputs.rbegin(); it != input.inputs.rend(); ++it) {
        std::uint32_t const newest = player.inputs.empty() ? player.lastAppliedInput : player.inputs.back().inputSeq;
        if (it->inputSeq <= newest)
            continue;
        if (it->inputSeq - player.lastAppliedInput > rtnp::MAX_INPUT_AHEAD)
            return false;
        player.inputs.push_back(*it);
        if (player.inputs.size() > rtnp::INPUT_HISTORY)
            player.inputs.pop_front();
    }
    return true;
}

void rtype::Game::removePlayer(std::uint8_t slot)
{
    if (slot >= _players.size() || !_players[slot] || _players[slot]->left)
        return;
    Player &player = *_players[slot];
    player.left = true;
    if (player.ship)
        _dying.insert(*player.ship);
    player.state = rtnp::PlayerState::Out;
    player.lives = 0;
    if (_phase == Phase::Running)
        broadcast(rtnp::GameEvent{.event = rtnp::GameEventType::PlayerLeft, .param = slot});
}

void rtype::Game::update()
{
    if (_phase == Phase::Idle || _phase == Phase::Over)
        return;
    processDeaths();
    // 30 Hz: every other 60 Hz tick. Sent before this tick's input is
    // applied, so a ship's position includes exactly the inputs up to
    // last_input_seq, as client prediction expects.
    if (_phase == Phase::Running && _tick % (rtnp::TICK_RATE / rtnp::SNAPSHOT_RATE) == 0)
        sendSnapshots();
    if (_phase == Phase::Running) {
        applyInputs();
        _shipControl(_engine);
        updatePlayers();
        updateWaves();
        checkEnd();
    }
    ++_tick;
}

std::optional<rtnp::GameOver> rtype::Game::takeResult()
{
    return std::exchange(_result, std::nullopt);
}

void rtype::Game::broadcast(rtnp::Message const &message)
{
    if (!_send)
        return;
    for (auto const &player : _players) {
        if (player && !player->left)
            _send(player->slot, message);
    }
}

void rtype::Game::sendStatus(Player const &player)
{
    broadcast(rtnp::PlayerStatus{
        .slot = player.slot, .state = player.state, .lives = player.lives, .score = player.score});
}

void rtype::Game::applyInputs()
{
    auto &controls = _engine.getRegistry().getComponents<ShipControl>();

    for (auto &player : _players) {
        if (!player)
            continue;
        // One input per tick; with nothing new, the previous buttons repeat.
        if (!player->inputs.empty()) {
            player->buttons = player->inputs.front().buttons;
            player->lastAppliedInput = player->inputs.front().inputSeq;
            player->inputs.pop_front();
        }
        if (player->ship && *player->ship < controls.size() && controls[*player->ship])
            controls[*player->ship]->buttons = player->buttons;
    }
}

void rtype::Game::processDeaths()
{
    auto &r = _engine.getRegistry();
    auto &replicated = r.getComponents<Replicated>();
    auto const &lives = r.getComponents<rengine::Life>();
    auto const &ships = r.getComponents<PlayerShip>();
    auto const &bounties = r.getComponents<Bounty>();
    rtnp::EntityDestroy batch;

    for (std::size_t i : _dying) {
        if (i >= replicated.size() || !replicated[i])
            continue;
        bool const killed = i < lives.size() && lives[i] && lives[i]->currentLife <= 0;
        if (i < ships.size() && ships[i] && _players[ships[i]->slot])
            onShipDestroyed(*_players[ships[i]->slot]);
        if (killed && i < bounties.size() && bounties[i] && bounties[i]->lastHitBy) {
            auto &shooter = _players[*bounties[i]->lastHitBy];
            if (shooter && !shooter->left) {
                shooter->score += bounties[i]->points;
                sendStatus(*shooter);
            }
        }
        batch.entities.push_back({replicated[i]->netId, killed ? rtnp::DestroyReason::Killed : rtnp::DestroyReason::Despawn});
        r.killEntity(r.entityFromIndex(i));
        if (batch.entities.size() == rtnp::MAX_DESTROY_PER_MESSAGE) {
            broadcast(batch);
            batch.entities.clear();
        }
    }
    if (!batch.entities.empty())
        broadcast(batch);
    _dying.clear();
}

void rtype::Game::onShipDestroyed(Player &player)
{
    player.ship.reset();
    if (player.left)
        return;
    if (player.lives > 0)
        --player.lives;
    if (player.lives > 0) {
        player.state = rtnp::PlayerState::Respawning;
        player.respawnTick = _tick + RESPAWN_DELAY;
    } else {
        player.state = rtnp::PlayerState::Out;
    }
    sendStatus(player);
}

void rtype::Game::updatePlayers()
{
    auto &r = _engine.getRegistry();

    for (auto &player : _players) {
        if (!player || player->left)
            continue;
        if (player->state == rtnp::PlayerState::Respawning && _tick >= player->respawnTick) {
            spawnShip(*player, true);
            player->state = rtnp::PlayerState::Alive;
            sendStatus(*player);
        }
        if (player->ship && _tick >= player->invulnerableUntil)
            r.removeComponent<rengine::Invinsible>(r.entityFromIndex(*player->ship));
    }
}

void rtype::Game::updateWaves()
{
    if (_wave >= WAVE_COUNT || _tick < _nextWaveTick)
        return;
    ++_wave;
    _nextWaveTick = _tick + WAVE_INTERVAL;

    std::uniform_real_distribution<float> lane(60.f, rtnp::PLAYFIELD_HEIGHT - 60.f - FLYER_H);
    std::uint32_t const count = std::min<std::uint32_t>(2 + _wave, 10);
    float const speed = 3.f + 0.4f * static_cast<float>(_wave);
    for (std::uint32_t i = 0; i < count; ++i)
        spawnFlyer(rtnp::PLAYFIELD_WIDTH + 40.f + static_cast<float>(i % 5) * 120.f, lane(_rng), speed);
    broadcast(rtnp::GameEvent{.event = rtnp::GameEventType::WaveStart, .param = _wave});
}

void rtype::Game::checkEnd()
{
    bool anyPlaying = false;

    for (auto const &player : _players) {
        if (player && !player->left && player->state != rtnp::PlayerState::Out)
            anyPlaying = true;
    }
    std::optional<rtnp::GameResult> result;
    if (!anyPlaying)
        result = rtnp::GameResult::Defeat;
    else if (_wave >= WAVE_COUNT && _dying.empty() && countEnemies() == 0)
        result = rtnp::GameResult::Victory;
    if (!result)
        return;

    rtnp::GameOver over{.result = *result};
    for (auto const &player : _players) {
        if (player)
            over.scores.push_back({player->slot, player->score});
    }
    _result = over;
    _phase = Phase::Over;
}

void rtype::Game::sendSnapshots()
{
    auto &r = _engine.getRegistry();
    auto const &replicated = r.getComponents<Replicated>();
    auto const &transforms = r.getComponents<rengine::Transform>();
    auto const &velocities = r.getComponents<rengine::Velocity>();
    auto const &lives = r.getComponents<rengine::Life>();
    auto const &invincibles = r.getComponents<rengine::Invinsible>();
    std::vector<std::pair<std::size_t, rtnp::EntityState>> states;

    for (std::size_t i = 0; i < replicated.size() && i < transforms.size(); ++i) {
        if (!replicated[i] || !transforms[i])
            continue;
        rtnp::EntityState s;
        s.entityId = replicated[i]->netId;
        s.type = replicated[i]->type;
        s.variant = replicated[i]->variant;
        s.flags = (i < invincibles.size() && invincibles[i]) ? rtnp::EntityFlags::INVULNERABLE : 0;
        s.hp = (i < lives.size() && lives[i]) ? static_cast<std::uint8_t>(std::clamp(lives[i]->currentLife, 0, 255)) : 0;
        s.x = rtnp::toPos(transforms[i]->position.x);
        s.y = rtnp::toPos(transforms[i]->position.y);
        if (i < velocities.size() && velocities[i]) {
            s.vx = rtnp::toVel(velocities[i]->x);
            s.vy = rtnp::toVel(velocities[i]->y);
        }
        states.emplace_back(i, s);
        if (states.size() == rtnp::SNAPSHOT_MAX_ENTITIES)
            break;
    }

    for (auto const &player : _players) {
        if (!player || player->left || !_send)
            continue;
        // The local ship goes first, so it is always in part 0.
        std::vector<rtnp::EntityState> ordered;
        ordered.reserve(states.size());
        for (auto const &[index, state] : states) {
            if (player->ship && index == *player->ship)
                ordered.insert(ordered.begin(), state);
            else
                ordered.push_back(state);
        }
        std::size_t const perPart = rtnp::SNAPSHOT_ENTITIES_PER_PART;
        std::size_t const partCount = std::max<std::size_t>(1, (ordered.size() + perPart - 1) / perPart);
        for (std::size_t part = 0; part < partCount; ++part) {
            auto const first = ordered.begin() + static_cast<std::ptrdiff_t>(std::min(ordered.size(), part * perPart));
            auto const last = ordered.begin() + static_cast<std::ptrdiff_t>(std::min(ordered.size(), (part + 1) * perPart));
            _send(player->slot, rtnp::WorldSnapshot{
                .serverTick = static_cast<std::uint32_t>(_engine.getTick()),
                .lastInputSeq = player->lastAppliedInput,
                .part = static_cast<std::uint8_t>(part),
                .partCount = static_cast<std::uint8_t>(partCount),
                .entities = std::vector<rtnp::EntityState>(first, last)});
        }
    }
}

rengine::entity_t rtype::Game::spawnReplicated(rtnp::EntityType type, std::uint8_t variant)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, Replicated{.netId = _nextNetId++, .type = type, .variant = variant});
    return e;
}

void rtype::Game::spawnShip(Player &player, bool invulnerable)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t ship = spawnReplicated(rtnp::EntityType::PlayerShip, player.slot);
    float const laneY = 200.f + static_cast<float>(player.slot) * 200.f;

    r.addComponent(ship, rengine::Transform(120.f, laneY));
    r.addComponent(ship, rengine::Velocity());
    r.addComponent(ship, rengine::HitBox(SHIP_W, SHIP_H));
    r.addComponent(ship, rengine::Life(3));
    r.addComponent(ship, rengine::Team(PLAYER_TEAM));
    r.addComponent(ship, rengine::KeepInWindow());
    r.addComponent(ship, PlayerShip{player.slot});
    r.addComponent(ship, ShipControl{});
    if (invulnerable) {
        r.addComponent(ship, rengine::Invinsible());
        player.invulnerableUntil = _tick + INVULNERABILITY;
    }
    player.ship = ship;
}

void rtype::Game::spawnShot(FireRequest const &request)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t shot = spawnReplicated(rtnp::EntityType::PlayerShot, 0);

    r.addComponent(shot, rengine::Transform(request.muzzle.x, request.muzzle.y));
    r.addComponent(shot, rengine::Velocity(SHOT_SPEED, 0));
    r.addComponent(shot, rengine::HitBox(SHOT_W, SHOT_H));
    r.addComponent(shot, rengine::Life(1));
    r.addComponent(shot, rengine::Damages(1));
    r.addComponent(shot, rengine::Team(PLAYER_TEAM));
    r.addComponent(shot, rengine::KillWhenOutOfWindow{});
    r.addComponent(shot, Owner{request.slot});
}

void rtype::Game::spawnFlyer(float x, float y, float speed)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t enemy = spawnReplicated(rtnp::EntityType::Flyer, 0);

    r.addComponent(enemy, rengine::Transform(x, y));
    r.addComponent(enemy, rengine::Velocity(-speed, 0));
    r.addComponent(enemy, rengine::HitBox(FLYER_W, FLYER_H));
    r.addComponent(enemy, rengine::Life(3));
    r.addComponent(enemy, rengine::Damages(3));
    r.addComponent(enemy, rengine::Team(ENEMY_TEAM));
    // Spawned up to ~560 px off-screen on the right: the margin keeps it
    // alive until it has crossed the screen and left on the left.
    r.addComponent(enemy, rengine::KillWhenOutOfWindow{.margin = 600.f});
    r.addComponent(enemy, Bounty{.points = FLYER_POINTS});
}

std::size_t rtype::Game::countEnemies()
{
    auto const &bounties = _engine.getRegistry().getComponents<Bounty>();

    return static_cast<std::size_t>(std::count_if(bounties.begin(), bounties.end(),
        [](auto const &b) { return b.has_value(); }));
}
