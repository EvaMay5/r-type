/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#include <iostream>
#include <unordered_set>
#include "GameClient.hpp"
#include "Interpolation.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"

namespace
{
    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    constexpr int SHIP_ROW = 1;
    constexpr float INTERPOLATION_TIME = 1.f / rtype::net::TICK_RATE;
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
    auto &r = _engine.getRegistry();

    for (auto const &[netId, entity] : _entities)
        r.killEntity(r.entityFromIndex(entity));
    _entities.clear();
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

    auto &r = _engine.getRegistry();
    auto &transforms = r.getComponents<rengine::Transform>();
    auto &interpolations = r.getComponents<rengine::Interpolation>();
    std::unordered_set<std::uint32_t> seen;

    for (auto const &state : snapshot.entities) {
        seen.insert(state.netId);
        auto it = _entities.find(state.netId);
        if (it == _entities.end()) {
            _entities.emplace(state.netId, spawn(state));
            continue;
        }
        auto &transform = transforms[it->second];
        auto &interp = interpolations[it->second];
        if (transform && interp)
            interp->retarget(transform->position, {state.x, state.y});
    }
    for (auto it = _entities.begin(); it != _entities.end();) {
        if (seen.contains(it->first)) {
            ++it;
            continue;
        }
        r.killEntity(r.entityFromIndex(it->second));
        it = _entities.erase(it);
    }
}

std::size_t rtype::GameClient::spawn(net::EntityState const &state)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::NetworkIdentity(state.netId, static_cast<std::uint8_t>(state.type)));
    r.addComponent(e, rengine::Transform(state.x, state.y));
    r.addComponent(e, rengine::Interpolation({state.x, state.y}, INTERPOLATION_TIME));
    switch (state.type) {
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
