/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameServer
*/

#include <algorithm>
#include <iostream>
#include "GameServer.hpp"
#include "Protocol.hpp"
#include "PlayerInput.hpp"
#include "NetworkIdentity.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "HitBox.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Team.hpp"
#include "KeepInWindow.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Projectile.hpp"
#include "DeathEvent.hpp"
#include "NetworkManager.hpp"
#include "SceneManager.hpp"

rtype::GameServer::GameServer(rengine::Engine &engine) :
    _engine(engine)
{
    _engine.getRegistry().registerComponent<PlayerInput>();
    _engine.getEventBus().subscribe<rengine::DeathEvent>(
        [this](rengine::DeathEvent const &e) { destroy(e.entity); });
}

rtype::GameServer::Client *rtype::GameServer::findClient(Endpoint const &endpoint)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [&endpoint](Client const &c) { return c.endpoint == endpoint; });
    return it == _clients.end() ? nullptr : &*it;
}

rtype::GameServer::Client *rtype::GameServer::findClient(std::uint32_t id)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [id](Client const &c) { return c.id == id; });
    return it == _clients.end() ? nullptr : &*it;
}

rtype::GameServer::Client *rtype::GameServer::addClient(Endpoint const &endpoint)
{
    if (_clients.size() >= net::MAX_CLIENTS)
        return nullptr;
    _clients.push_back(Client{
        .endpoint = endpoint,
        .id = _nextClientId++,
        .lastSequence = std::nullopt,
        .lastSeen = Clock::now(),
    });
    std::cout << "[Server] " << endpoint << " connected as client " << _clients.back().id << " ("
              << _clients.size() << "/" << net::MAX_CLIENTS << ")" << std::endl;
    return &_clients.back();
}

void rtype::GameServer::removeClient(Endpoint const &endpoint)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [&endpoint](Client const &c) { return c.endpoint == endpoint; });
    if (it == _clients.end())
        return;
    if (it->ship)
        destroy(*it->ship);
    _clients.erase(it);
    std::cout << "[Server] " << endpoint << " left (" << _clients.size() << "/" << net::MAX_CLIENTS
              << ")" << std::endl;
}

void rtype::GameServer::removeTimedOutClients()
{
    auto const now = Clock::now();
    std::vector<Endpoint> timedOut;

    for (auto const &client : _clients)
        if (now - client.lastSeen > CLIENT_TIMEOUT)
            timedOut.push_back(client.endpoint);
    for (auto const &endpoint : timedOut)
        removeClient(endpoint);
}

void rtype::GameServer::sendTo(Endpoint const &endpoint, std::span<const std::uint8_t> data)
{
    _engine.getModule<rengine::NetworkManager>().sendTo(data, endpoint);
}

void rtype::GameServer::broadcast(std::span<const std::uint8_t> data)
{
    for (auto const &client : _clients)
        sendTo(client.endpoint, data);
}

void rtype::GameServer::startPlaying(Client &client, std::size_t slot)
{
    std::optional<std::size_t> ship = spawnShip(slot);

    if (!ship) {
        std::cerr << "[Server] cannot spawn the ship of client " << client.id << std::endl;
        return;
    }
    client.inGame = true;
    client.ship = ship;
    client.shipNetId =
        _engine.getRegistry().getComponents<rengine::NetworkIdentity>()[*ship]->netId;
    client.lastSequence.reset();
    _playing = true;
}

void rtype::GameServer::stopPlaying()
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();

    for (std::size_t i = 0; i < ids.size(); ++i)
        if (ids[i])
            r.killEntity(r.entityFromIndex(i));
    for (auto &client : _clients) {
        client.inGame = false;
        client.ship.reset();
        client.shipNetId = 0;
    }
    _playing = false;
}

rengine::entity_t rtype::GameServer::spawnReplicated(std::uint8_t type)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::NetworkIdentity(_nextNetId++, type));
    return e;
}

std::optional<std::size_t> rtype::GameServer::spawnShip(std::size_t slot)
{
    auto const ship = _engine.getModule<rengine::SceneManager>().instantiate(
        "player", {{"Transform", {{"x", 10.f}, {"y", 80.f + slot * 80.f}}}}, false);

    if (!ship)
        return std::nullopt;
    return *ship;
}

std::size_t rtype::GameServer::spawnMissile(float x, float y)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t missile =
        spawnReplicated(static_cast<std::uint8_t>(net::EntityType::PlayerMissile));

    r.addComponent(missile, rengine::Transform(x, y));
    r.addComponent(missile, rengine::Velocity(7, 0));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(1));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    _engine.getModule<rengine::SceneManager>().track(missile);
    return missile;
}

std::size_t rtype::GameServer::spawnEnemyMissile(float x, float y, float vx, float vy)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t missile =
        spawnReplicated(static_cast<std::uint8_t>(net::EntityType::EnemyMissile));

    r.addComponent(missile, rengine::Transform(x, y));
    r.addComponent(missile, rengine::Velocity(vx, vy));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(3));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(ENEMY_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    _engine.getModule<rengine::SceneManager>().track(missile);
    return missile;
}

std::vector<rengine::Vector2f> rtype::GameServer::playerPositions()
{
    auto const &transforms = _engine.getRegistry().getComponents<rengine::Transform>();
    std::vector<rengine::Vector2f> positions;

    for (auto const &client : _clients)
        if (client.ship && *client.ship < transforms.size() && transforms[*client.ship])
            positions.push_back(transforms[*client.ship]->position);
    return positions;
}

void rtype::GameServer::destroy(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();

    if (entity >= ids.size() || !ids[entity])
        return;
    for (auto &client : _clients)
        if (client.ship == entity)
            client.ship.reset();
    r.killEntity(r.entityFromIndex(entity));
}
