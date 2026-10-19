/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#include <cmath>
#include <iostream>
#include <unordered_set>
#include "GameClient.hpp"
#include "Interpolation.hpp"
#include "Movement.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"

namespace
{
    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    constexpr int SHIP_ROW = 1;
    // Share of the render clock's error corrected each frame: slow enough to stay invisible
    constexpr double RENDER_DRIFT_CORRECTION = 0.02;
    // About 2 s of inputs: only reached if the server stops acknowledging them
    constexpr std::size_t MAX_PENDING_INPUTS = 120;
}

rtype::GameClient::GameClient(rengine::Engine &engine) :
    _engine(engine),
    _playerTexture(engine.getRessourceManager().getTexture("assets/player.gif")),
    _enemyTexture(engine.getRessourceManager().getTexture("assets/enemy.gif")),
    _missileTexture(engine.getRessourceManager().getTexture("assets/missile.png")),
    _shootSound(engine.getRessourceManager().getSoundBuffer("assets/CMN.BD_00013.wav")),
    _shipAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"idle",     rengine::AnimationClip(SHIP_W, SHIP_H, {{2, SHIP_ROW}}, 0)},
        {"tiltUp",   rengine::AnimationClip(SHIP_W, SHIP_H, {{3, SHIP_ROW}, {4, SHIP_ROW}}, 300, false)},
        {"tiltDown", rengine::AnimationClip(SHIP_W, SHIP_H, {{1, SHIP_ROW}, {0, SHIP_ROW}}, 300, false)},
    })),
    _enemyAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    }))
{}

void rtype::GameClient::onWelcome(std::uint32_t shipNetId)
{
    if (!_localNetId)
        std::cout << "[Client] connected, ship netId " << shipNetId << std::endl;
    _localNetId = shipNetId;
    touch();
}

void rtype::GameClient::resetConnection()
{
    if (_localShip)
        killEntity(*_localShip);
    for (auto const &[netId, remote] : _remotes)
        if (remote.entity)
            killEntity(*remote.entity);
    _localShip.reset();
    _pendingInputs.clear();
    _remotes.clear();
    _renderTime.reset();
    _localNetId.reset();
    _lastSnapshotTick.reset();
}

bool rtype::GameClient::shouldSendConnect()
{
    auto const now = Clock::now();

    if (isConnected() || now - _lastConnectAttempt < CONNECT_RETRY)
        return false;
    _lastConnectAttempt = now;
    return true;
}

void rtype::GameClient::applySnapshot(net::SnapshotPacket const &snapshot)
{
    if (_lastSnapshotTick && static_cast<std::int32_t>(snapshot.tick - *_lastSnapshotTick) <= 0)
        return;
    _lastSnapshotTick = snapshot.tick;

    double const time = snapshot.tick / static_cast<double>(net::TICK_RATE);
    std::unordered_set<std::uint32_t> seen;

    _latestServerTime = time;
    if (!_renderTime || std::abs(*_renderTime - (time - INTERPOLATION_DELAY)) > RENDER_RESYNC)
        _renderTime = time - INTERPOLATION_DELAY;
    for (auto const &state : snapshot.entities) {
        sf::Vector2f const position{state.x, state.y};
        seen.insert(state.netId);
        if (state.netId == _localNetId) {
            if (!_localShip) {
                _localShip = spawn(state.netId, state.type, position);
                _predicted = position;
            }
            reconcile(position, snapshot.ackInput);
            continue;
        }
        auto [it, inserted] = _remotes.try_emplace(state.netId, Remote{.type = state.type});
        it->second.samples.push_back({time, position});
    }
    if (_localShip && !seen.contains(*_localNetId)) {
        killEntity(*_localShip);
        _localShip.reset();
        _pendingInputs.clear();
    }
    // Removed only once the render clock gets there, like they were spawned
    for (auto &[netId, remote] : _remotes)
        if (!remote.despawnAt && !seen.contains(netId))
            remote.despawnAt = time;
}

void rtype::GameClient::predict(std::uint32_t sequence, std::uint8_t keys)
{
    if (!_localShip)
        return;
    _pendingInputs.emplace_back(sequence, keys);
    if (_pendingInputs.size() > MAX_PENDING_INPUTS)
        _pendingInputs.pop_front();
    _predicted = applyMove(_predicted, keys, area());
    moveEntity(*_localShip, _predicted);
}

void rtype::GameClient::reconcile(sf::Vector2f server, std::uint32_t ackInput)
{
    // The server position already includes every input up to ackInput: replay the others on it
    while (!_pendingInputs.empty() && static_cast<std::int32_t>(_pendingInputs.front().first - ackInput) <= 0)
        _pendingInputs.pop_front();
    for (auto const &[sequence, keys] : _pendingInputs)
        server = applyMove(server, keys, area());
    if (server == _predicted)
        return;
    _predicted = server;
    moveEntity(*_localShip, server);
}

void rtype::GameClient::updateRemotes(float dt)
{
    if (!_renderTime)
        return;
    double &now = *_renderTime;
    now += dt;
    now += (_latestServerTime - INTERPOLATION_DELAY - now) * RENDER_DRIFT_CORRECTION;

    for (auto it = _remotes.begin(); it != _remotes.end();) {
        auto &remote = it->second;
        auto &samples = remote.samples;
        if (remote.despawnAt && now >= *remote.despawnAt) {
            if (remote.entity)
                killEntity(*remote.entity);
            it = _remotes.erase(it);
            continue;
        }
        while (samples.size() >= 2 && samples[1].time <= now)
            samples.pop_front();
        if (samples.empty() || samples.front().time > now) {
            ++it;
            continue;
        }
        // samples[0] <= now < samples[1]; with a single sample, hold it until the next one
        sf::Vector2f position = samples.front().position;
        if (samples.size() >= 2) {
            auto const &[t0, p0] = samples[0];
            auto const &[t1, p1] = samples[1];
            position = p0 + (p1 - p0) * static_cast<float>((now - t0) / (t1 - t0));
        }
        if (remote.entity)
            moveEntity(*remote.entity, position);
        else
            remote.entity = spawn(it->first, remote.type, position);
        ++it;
    }
}

sf::Vector2f rtype::GameClient::area() const
{
    auto const &config = _engine.getConfig();
    return {static_cast<float>(config.width), static_cast<float>(config.height)};
}

void rtype::GameClient::moveEntity(std::size_t entity, sf::Vector2f position)
{
    auto &interpolations = _engine.getRegistry().getComponents<rengine::Interpolation>();

    if (entity >= interpolations.size() || !interpolations[entity])
        return;
    // Duration 0: InterpolationSystem puts the Transform on `to`, and
    // ShipAnimationSystem reads the direction from `to - from`
    interpolations[entity]->from = interpolations[entity]->to;
    interpolations[entity]->to = position;
}

void rtype::GameClient::killEntity(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    r.killEntity(r.entityFromIndex(entity));
}

std::size_t rtype::GameClient::spawn(std::uint32_t netId, net::EntityType type, sf::Vector2f position)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::NetworkIdentity(netId, static_cast<std::uint8_t>(type)));
    r.addComponent(e, rengine::Transform(position.x, position.y));
    r.addComponent(e, rengine::Interpolation(position, 0.f));
    switch (type) {
        case net::EntityType::Player:
            r.addComponent(e, rengine::Sprite(_playerTexture));
            r.addComponent(e, rengine::Animation(_shipAnimations, "idle"));
            r.addComponent(e, PlayerShip{});
            break;
        case net::EntityType::Enemy:
            r.addComponent(e, rengine::Sprite(_enemyTexture));
            r.addComponent(e, rengine::Animation(_enemyAnimations, "fly"));
            break;
        case net::EntityType::PlayerMissile:
            r.addComponent(e, rengine::Sprite(_missileTexture));
            _engine.getSoundManager().play({.buffer = _shootSound, .volume = 20.f, .pitch = 1.2f});
            break;
        default:
            r.addComponent(e, rengine::Sprite(_engine.getRessourceManager().getDefaultTexture()));
            break;
    }
    return e;
}
