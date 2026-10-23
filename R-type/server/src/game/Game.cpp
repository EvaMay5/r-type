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
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "PlayerInput.hpp"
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

    r.registerComponent<PlayerShip>();
    r.registerComponent<PlayerInput>();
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
        auto const &identity = _engine.getRegistry().getComponents<rengine::NetworkIdentity>()[*player.ship];
        ships.push_back({slot, identity->netId});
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
    auto const &identities = r.getComponents<rengine::NetworkIdentity>();

    for (std::size_t i = 0; i < identities.size(); ++i) {
        if (identities[i])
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
    std::uint32_t const applied = lastInputSeq(player);
    auto &inputs = _engine.getRegistry().getComponents<PlayerInput>();
    PlayerInput *ship = player.ship && *player.ship < inputs.size() && inputs[*player.ship] ? &*inputs[*player.ship] : nullptr;

    // Oldest first, keeping only inputs newer than what is applied or queued.
    for (auto it = input.inputs.rbegin(); it != input.inputs.rend(); ++it) {
        std::uint32_t const newest = ship && !ship->queue.empty() ? ship->queue.back().inputSeq : lastInputSeq(player);
        if (it->inputSeq <= newest)
            continue;
        if (it->inputSeq - applied > rtnp::MAX_INPUT_AHEAD)
            return false;
        if (!ship) {
            // No ship to move (respawning): the input is applied with no effect.
            player.lastAppliedInput = it->inputSeq;
            continue;
        }
        ship->queue.push_back(*it);
        if (ship->queue.size() > PlayerInput::MAX_QUEUED)
            ship->queue.pop_front();
    }
    return true;
}

std::uint32_t rtype::Game::lastInputSeq(Player const &player) const
{
    auto const &inputs = _engine.getRegistry().getComponents<PlayerInput>();

    if (player.ship && *player.ship < inputs.size() && inputs[*player.ship])
        return inputs[*player.ship]->lastApplied;
    return player.lastAppliedInput;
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
    if (_phase == Phase::Running) {
        updatePlayers();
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

void rtype::Game::processDeaths()
{
    auto &r = _engine.getRegistry();
    auto &identities = r.getComponents<rengine::NetworkIdentity>();
    auto const &lives = r.getComponents<rengine::Life>();
    auto const &ships = r.getComponents<PlayerShip>();
    auto const &bounties = r.getComponents<Bounty>();
    rtnp::EntityDestroy batch;

    for (std::size_t i : _dying) {
        if (i >= identities.size() || !identities[i])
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
        batch.entities.push_back({identities[i]->netId, killed ? rtnp::DestroyReason::Killed : rtnp::DestroyReason::Despawn});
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
    player.lastAppliedInput = lastInputSeq(player);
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

bool rtype::Game::waveDue() const
{
    return _phase == Phase::Running && _wave < WAVE_COUNT && _tick >= _nextWaveTick;
}

std::uint32_t rtype::Game::startWave()
{
    ++_wave;
    _nextWaveTick = _tick + WAVE_INTERVAL;
    broadcast(rtnp::GameEvent{.event = rtnp::GameEventType::WaveStart, .param = _wave});
    return _wave;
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

rengine::entity_t rtype::Game::spawnReplicated(rtnp::EntityType type)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::NetworkIdentity(_nextNetId++, static_cast<std::uint8_t>(type)));
    return e;
}

void rtype::Game::spawnShip(Player &player, bool invulnerable)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t ship = spawnReplicated(rtnp::EntityType::PlayerShip);
    float const laneY = 200.f + static_cast<float>(player.slot) * 200.f;

    r.addComponent(ship, rengine::Transform(120.f, laneY));
    r.addComponent(ship, rengine::Velocity());
    r.addComponent(ship, rengine::HitBox(SHIP_W, SHIP_H));
    r.addComponent(ship, rengine::Life(3));
    r.addComponent(ship, rengine::Team(PLAYER_TEAM));
    r.addComponent(ship, rengine::KeepInWindow());
    r.addComponent(ship, PlayerShip{player.slot});
    r.addComponent(ship, PlayerInput{.lastApplied = player.lastAppliedInput});
    if (invulnerable) {
        r.addComponent(ship, rengine::Invinsible());
        player.invulnerableUntil = _tick + INVULNERABILITY;
    }
    player.ship = ship;
}

void rtype::Game::spawnShot(FireRequest const &request)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t shot = spawnReplicated(rtnp::EntityType::PlayerShot);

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
    rengine::entity_t enemy = spawnReplicated(rtnp::EntityType::Flyer);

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
