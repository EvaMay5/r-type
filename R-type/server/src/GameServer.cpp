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
#include "DeathEvent.hpp"
#include "NetworkManager.hpp"
#include "SceneManager.hpp"
#include "Lifetime.hpp"
#include "NetState.hpp"

namespace {
    using rtype::net::EntityType;

    struct ProjectileSpec
    {
        rengine::Vector2f sprite;
        rengine::Vector2f hitbox;
        int life;
    };

    std::optional<ProjectileSpec> projectileSpec(EntityType type)
    {
        switch (type) {
        case EntityType::BossFireball:
            return ProjectileSpec{{16.f, 15.f}, {12.f, 11.f}, 1};
        case EntityType::BossOrb:
            return ProjectileSpec{{16.f, 16.f}, {12.f, 12.f}, 1};
        case EntityType::BossSpinner:
            return ProjectileSpec{{22.f, 21.f}, {16.f, 16.f}, 1};
        case EntityType::EnemyMissile:
            return ProjectileSpec{{16.f, 4.f}, {16.f, 4.f}, 1};
        default:
            return std::nullopt;
        }
    }

    bool isEnemyProjectile(std::uint8_t type)
    {
        return projectileSpec(static_cast<EntityType>(type)).has_value();
    }

    constexpr float SMALL_EXPLOSION_SIZE = 32.f;
    constexpr float BIG_EXPLOSION_SIZE = 64.f;
    constexpr int SMALL_EXPLOSION_TICKS = 24;
    constexpr int BIG_EXPLOSION_TICKS = 30;
    constexpr int BOSS_EXPLOSIONS = 16;
    constexpr int BOSS_EXPLOSION_GAP = 6;
}

rtype::GameServer::GameServer(rengine::Engine &engine) :
    _engine(engine)
{
    _engine.getRegistry().registerComponent<PlayerInput>();
    _engine.getRegistry().registerComponent<NetState>();
    _engine.getRegistry().registerComponent<Lifetime>();
    _engine.getEventBus().subscribe<rengine::DeathEvent>(
        [this](rengine::DeathEvent const &e) { onDeath(e.entity); });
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
    _explosions.clear();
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
    _engine.getModule<rengine::SceneManager>().track(missile);
    return missile;
}

std::optional<std::size_t> rtype::GameServer::spawnProjectile(net::EntityType type, float x,
                                                              float y, float vx, float vy)
{
    auto const spec = projectileSpec(type);

    if (!spec)
        return std::nullopt;
    auto &r = _engine.getRegistry();
    rengine::entity_t projectile = spawnReplicated(static_cast<std::uint8_t>(type));
    rengine::Vector2f const offset = (spec->sprite - spec->hitbox) * 0.5f;

    r.addComponent(projectile, rengine::Transform(x - spec->sprite.x / 2, y - spec->sprite.y / 2));
    r.addComponent(projectile, rengine::Velocity(vx, vy));
    r.addComponent(projectile, rengine::HitBox(spec->hitbox.x, spec->hitbox.y, offset.x, offset.y));
    r.addComponent(projectile, rengine::Damages(3));
    r.addComponent(projectile, rengine::Life(spec->life));
    r.addComponent(projectile, rengine::Team(ENEMY_TEAM));
    r.addComponent(projectile, rengine::KillWhenOutOfWindow{.margin = 40.f});
    _engine.getModule<rengine::SceneManager>().track(projectile);
    return projectile;
}

void rtype::GameServer::scheduleExplosion(rengine::Vector2f center, bool big, int delay)
{
    if (delay <= 0)
        spawnExplosion(center, big);
    else
        _explosions.push_back({center, big, delay});
}

void rtype::GameServer::updateScheduledEffects()
{
    std::vector<ScheduledExplosion> due;

    std::erase_if(_explosions, [&due](ScheduledExplosion &e) {
        if (--e.delay > 0)
            return false;
        due.push_back(e);
        return true;
    });
    for (auto const &e : due)
        spawnExplosion(e.center, e.big);
}

void rtype::GameServer::spawnExplosion(rengine::Vector2f center, bool big)
{
    auto &r = _engine.getRegistry();
    auto const type = big ? net::EntityType::BigExplosion : net::EntityType::Explosion;
    float const size = big ? BIG_EXPLOSION_SIZE : SMALL_EXPLOSION_SIZE;
    rengine::entity_t effect = spawnReplicated(static_cast<std::uint8_t>(type));

    r.addComponent(effect, rengine::Transform(center.x - size / 2, center.y - size / 2));
    r.addComponent(effect, Lifetime{big ? BIG_EXPLOSION_TICKS : SMALL_EXPLOSION_TICKS});
    _engine.getModule<rengine::SceneManager>().track(effect);
}

std::optional<rengine::Vector2f> rtype::GameServer::centerOf(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &transforms = r.getComponents<rengine::Transform>();
    auto const &hitboxes = r.getComponents<rengine::HitBox>();

    if (entity >= transforms.size() || !transforms[entity])
        return std::nullopt;
    if (entity >= hitboxes.size() || !hitboxes[entity])
        return transforms[entity]->position;
    auto const bounds = hitboxes[entity]->boundsAt(transforms[entity]->position);
    return bounds.position + bounds.size * 0.5f;
}

std::vector<rengine::Vector2f> rtype::GameServer::playerCenters()
{
    auto const &ids = _engine.getRegistry().getComponents<rengine::NetworkIdentity>();
    std::vector<rengine::Vector2f> centers;

    for (std::size_t i = 0; i < ids.size(); ++i)
        if (ids[i] && ids[i]->type == static_cast<std::uint8_t>(net::EntityType::Player))
            if (auto const center = centerOf(i))
                centers.push_back(*center);
    return centers;
}

void rtype::GameServer::onDeath(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();
    auto const &lives = r.getComponents<rengine::Life>();

    if (entity >= ids.size() || !ids[entity])
        return;
    // Leaving the screen also publishes a DeathEvent: only real kills explode.
    bool const killed = entity < lives.size() && lives[entity] && lives[entity]->currentLife <= 0;
    auto const type = static_cast<net::EntityType>(ids[entity]->type);
    if (killed && type == net::EntityType::Boss)
        explodeBoss(entity);
    else if (killed && (type == net::EntityType::Enemy || type == net::EntityType::Player))
        if (auto const center = centerOf(entity))
            scheduleExplosion(*center, false);
    destroy(entity);
}

void rtype::GameServer::explodeBoss(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();
    auto const &transforms = r.getComponents<rengine::Transform>();
    auto const &hitboxes = r.getComponents<rengine::HitBox>();
    auto const center = centerOf(entity);

    if (!center)
        return;
    rengine::Vector2f half{40.f, 80.f};
    if (entity < hitboxes.size() && hitboxes[entity])
        half = hitboxes[entity]->size * 0.5f;
    std::uniform_real_distribution<float> dx(-half.x - 30.f, half.x);
    std::uniform_real_distribution<float> dy(-half.y, half.y);
    for (int i = 0; i < BOSS_EXPLOSIONS; ++i)
        scheduleExplosion(*center + rengine::Vector2f{dx(_rng), dy(_rng)}, i % 3 == 0,
                          i * BOSS_EXPLOSION_GAP);
    scheduleExplosion(*center, true, BOSS_EXPLOSIONS * BOSS_EXPLOSION_GAP);

    // The boss takes its projectiles and minions down with it.
    std::vector<std::size_t> victims;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i == entity || !ids[i])
            continue;
        if (isEnemyProjectile(ids[i]->type) ||
            ids[i]->type == static_cast<std::uint8_t>(net::EntityType::Enemy))
            victims.push_back(i);
    }
    for (auto const victim : victims) {
        if (victim < transforms.size() && transforms[victim])
            if (auto const c = centerOf(victim))
                scheduleExplosion(*c, false, 1 + static_cast<int>(victim % 20));
        destroy(victim);
    }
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
