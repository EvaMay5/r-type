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
#include "Invinsible.hpp"
#include "Projectile.hpp"
#include "Lifetime.hpp"
#include "NetState.hpp"
#include "PowerUp.hpp"
#include "ShipUpgrades.hpp"
#include "Charge.hpp"
#include "DeathEvent.hpp"
#include "NetworkManager.hpp"
#include "SceneManager.hpp"

rtype::GameServer::GameServer(rengine::Engine &engine) :
    _engine(engine)
{
    _engine.getRegistry().registerComponent<PlayerInput>();
    _engine.getRegistry().registerComponent<NetState>();
    _engine.getRegistry().registerComponent<Lifetime>();
    _engine.getRegistry().registerComponent<PowerUp>();
    _engine.getRegistry().registerComponent<ShipUpgrades>();
    _engine.getEventBus().subscribe<rengine::DeathEvent>(
        [this](rengine::DeathEvent const &e) { onDeath(e.entity); });
}

rtype::GameServer::ClientRef rtype::GameServer::findClient(Endpoint const &endpoint)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [&endpoint](Client const &c) { return c.endpoint == endpoint; });
    if (it == _clients.end())
        return std::nullopt;
    return std::ref(*it);
}

rtype::GameServer::ClientRef rtype::GameServer::findClient(std::uint32_t id)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [id](Client const &c) { return c.id == id; });
    if (it == _clients.end())
        return std::nullopt;
    return std::ref(*it);
}

rtype::GameServer::ClientRef rtype::GameServer::addClient(Endpoint const &endpoint)
{
    if (_clients.size() >= net::MAX_CLIENTS)
        return std::nullopt;
    _clients.push_back(Client{
        .endpoint = endpoint,
        .id = _nextClientId++,
        .lastSequence = std::nullopt,
        .lastSeen = Clock::now(),
    });
    std::cout << "[Server] " << endpoint << " connected as client " << _clients.back().id << " ("
              << _clients.size() << "/" << net::MAX_CLIENTS << ")" << std::endl;
    return std::ref(_clients.back());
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
    _enemyKillSites.clear();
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
    auto &r = _engine.getRegistry();
    r.addComponent(r.entityFromIndex(*ship), NetState{.value = static_cast<std::uint8_t>(slot)});
    r.addComponent(r.entityFromIndex(*ship), ShipUpgrades{});
    return *ship;
}

std::size_t rtype::GameServer::spawnMissile(float x, float y, int damage)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t missile =
        spawnReplicated(static_cast<std::uint8_t>(net::EntityType::PlayerMissile));

    r.addComponent(missile, rengine::Transform(x, y));
    r.addComponent(missile, rengine::Velocity(7, 0));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(damage));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    _engine.getModule<rengine::SceneManager>().track(missile);
    return missile;
}

std::size_t rtype::GameServer::spawnChargedMissile(float x, float y, std::uint8_t level,
                                                   int bonusDamage)
{
    auto &r = _engine.getRegistry();
    auto const &spec = charge::beam(level);
    rengine::entity_t missile =
        spawnReplicated(static_cast<std::uint8_t>(net::EntityType::ChargedMissile));

    r.addComponent(missile, rengine::Transform(x, y - spec.height / 2.f));
    r.addComponent(missile, rengine::Velocity(charge::BEAM_SPEED, 0));
    r.addComponent(missile, rengine::HitBox(spec.width, spec.height));
    r.addComponent(missile, rengine::Damages(spec.damage + bonusDamage));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    r.addComponent(missile, NetState{.value = level});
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

namespace {
    struct ProjectileSpec
    {
        rengine::Vector2f sprite;
        rengine::Vector2f hitbox;
        int life;
    };

    std::optional<ProjectileSpec> projectileSpec(rtype::net::EntityType type)
    {
        using rtype::net::EntityType;
        switch (type) {
        case EntityType::BioBossFireball:
            return ProjectileSpec{{16.f, 15.f}, {12.f, 11.f}, 1};
        case EntityType::BioBossOrb:
            return ProjectileSpec{{16.f, 16.f}, {12.f, 12.f}, 1};
        case EntityType::BioBossSpinner:
            return ProjectileSpec{{22.f, 21.f}, {16.f, 16.f}, 1};
        case EntityType::EnemyMissile:
            return ProjectileSpec{{16.f, 4.f}, {16.f, 4.f}, 1};
        case EntityType::Rocket:
            return ProjectileSpec{{12.f, 12.f}, {8.f, 8.f}, 1};
        case EntityType::Plasma:
            return ProjectileSpec{{14.f, 14.f}, {8.f, 8.f}, 1};
        default:
            return std::nullopt;
        }
    }

    bool isBoss(rtype::net::EntityType type)
    {
        return type == rtype::net::EntityType::Boss || type == rtype::net::EntityType::BioBoss;
    }

    // A regular (non-boss) enemy ship: explodes when killed.
    bool isEnemyShip(rtype::net::EntityType type)
    {
        using rtype::net::EntityType;
        switch (type) {
        case EntityType::Enemy:
        case EntityType::Zigzag:
        case EntityType::Seeker:
        case EntityType::Walker:
        case EntityType::Mine:
        case EntityType::Hopper:
        case EntityType::Gunship:
            return true;
        default:
            return false;
        }
    }

    bool isEnemyThreat(rtype::net::EntityType type)
    {
        using rtype::net::EntityType;
        if (isEnemyShip(type))
            return true;
        switch (type) {
        case EntityType::EnemyMissile:
        case EntityType::BossMissile:
        case EntityType::BioBossFireball:
        case EntityType::BioBossOrb:
        case EntityType::BioBossSpinner:
        case EntityType::Rocket:
        case EntityType::Plasma:
            return true;
        default:
            return false;
        }
    }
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

    r.addComponent(projectile,
                   rengine::Transform(x - spec->sprite.x / 2.f, y - spec->sprite.y / 2.f));
    r.addComponent(projectile, rengine::Velocity(vx, vy));
    r.addComponent(projectile, rengine::HitBox(spec->hitbox.x, spec->hitbox.y, offset.x, offset.y));
    r.addComponent(projectile, rengine::Damages(3));
    r.addComponent(projectile, rengine::Life(spec->life));
    r.addComponent(projectile, rengine::Team(ENEMY_TEAM));
    r.addComponent(projectile, rengine::KillWhenOutOfWindow{.margin = 40.f});
    // Tagged as a projectile: player missiles pass through it instead of cancelling it.
    r.addComponent(projectile, rengine::Projectile());
    _engine.getModule<rengine::SceneManager>().track(projectile);
    return projectile;
}

std::size_t rtype::GameServer::spawnPowerUp(net::PowerUpKind kind, rengine::Vector2f center)
{
    constexpr float SIZE = 24.f;
    constexpr float DRIFT_SPEED = -1.5f;
    auto &r = _engine.getRegistry();
    rengine::entity_t powerUp =
        spawnReplicated(static_cast<std::uint8_t>(net::EntityType::PowerUp));

    r.addComponent(powerUp, rengine::Transform(center.x - SIZE / 2.f, center.y - SIZE / 2.f));
    r.addComponent(powerUp, rengine::Velocity(DRIFT_SPEED, 0));
    r.addComponent(powerUp, rengine::HitBox(SIZE, SIZE));
    r.addComponent(powerUp, rengine::KillWhenOutOfWindow());
    r.addComponent(powerUp, PowerUp{.kind = kind});
    r.addComponent(powerUp, NetState{.value = static_cast<std::uint8_t>(kind)});
    _engine.getModule<rengine::SceneManager>().track(powerUp);
    return powerUp;
}

std::vector<rengine::Vector2f> rtype::GameServer::playerCenters()
{
    std::vector<rengine::Vector2f> centers;

    for (auto const &client : _clients)
        if (client.ship)
            centers.push_back(centerOf(*client.ship));
    return centers;
}

rengine::Vector2f rtype::GameServer::centerOf(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &transforms = r.getComponents<rengine::Transform>();
    auto const &hitboxes = r.getComponents<rengine::HitBox>();

    if (entity >= transforms.size() || !transforms[entity])
        return {0.f, 0.f};
    rengine::Vector2f const position = transforms[entity]->position;
    if (entity >= hitboxes.size() || !hitboxes[entity])
        return position;
    auto const bounds = hitboxes[entity]->boundsAt(position);
    return bounds.position + bounds.size * 0.5f;
}

void rtype::GameServer::scheduleExplosion(rengine::Vector2f center, bool big, int delay)
{
    _explosions.push_back({center, big, delay});
}

void rtype::GameServer::updateScheduledEffects()
{
    std::vector<ScheduledExplosion> due;

    std::erase_if(_explosions, [&due](ScheduledExplosion &explosion) {
        if (explosion.delay-- > 0)
            return false;
        due.push_back(explosion);
        return true;
    });
    for (auto const &explosion : due)
        spawnExplosion(explosion.center, explosion.big);
}

void rtype::GameServer::spawnExplosion(rengine::Vector2f center, bool big)
{
    auto &r = _engine.getRegistry();
    auto const type = big ? net::EntityType::BigExplosion : net::EntityType::Explosion;
    float const size = big ? 64.f : 32.f;
    rengine::entity_t explosion = spawnReplicated(static_cast<std::uint8_t>(type));

    r.addComponent(explosion, rengine::Transform(center.x - size / 2.f, center.y - size / 2.f));
    r.addComponent(explosion, Lifetime{.ticks = big ? 30 : 24});
    _engine.getModule<rengine::SceneManager>().track(explosion);
}

void rtype::GameServer::onDeath(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();
    auto const &lives = r.getComponents<rengine::Life>();

    if (entity >= ids.size() || !ids[entity])
        return;
    // KillWhenOutOfWindow also publishes DeathEvent: only explode on a real kill.
    bool const killed = entity < lives.size() && lives[entity] && lives[entity]->currentLife <= 0;
    auto const type = static_cast<net::EntityType>(ids[entity]->type);
    if (killed && isEnemyShip(type))
        _enemyKillSites.push_back(centerOf(entity));
    if (killed && isBoss(type))
        explodeBoss(entity);
    else if (killed && type == net::EntityType::Gunship)
        explodeGunship(entity);
    else if (killed && (isEnemyShip(type) || type == net::EntityType::Player))
        scheduleExplosion(centerOf(entity), false);
    destroy(entity);
}

void rtype::GameServer::explodeBoss(std::size_t entity)
{
    constexpr int CHAIN = 16;
    constexpr int CHAIN_GAP = 6;
    auto &r = _engine.getRegistry();
    auto const &transforms = r.getComponents<rengine::Transform>();
    auto const &hitboxes = r.getComponents<rengine::HitBox>();
    rengine::Vector2f const center = centerOf(entity);
    rengine::FloatRect area{center, {0.f, 0.f}};

    if (entity < hitboxes.size() && hitboxes[entity] && entity < transforms.size() &&
        transforms[entity])
        area = hitboxes[entity]->boundsAt(transforms[entity]->position);
    std::uniform_real_distribution<float> randomX(area.position.x - 30.f,
                                                  area.position.x + area.size.x);
    std::uniform_real_distribution<float> randomY(area.position.y, area.position.y + area.size.y);
    for (int i = 0; i < CHAIN; ++i)
        scheduleExplosion({randomX(_rng), randomY(_rng)}, i % 3 == 2, i * CHAIN_GAP);
    scheduleExplosion(center, true, CHAIN * CHAIN_GAP);

    auto const &ids = r.getComponents<rengine::NetworkIdentity>();
    std::vector<std::size_t> doomed;
    for (std::size_t i = 0; i < ids.size(); ++i)
        if (i != entity && ids[i] && isEnemyThreat(static_cast<net::EntityType>(ids[i]->type)))
            doomed.push_back(i);
    for (std::size_t i = 0; i < doomed.size(); ++i) {
        scheduleExplosion(centerOf(doomed[i]), false, 1 + static_cast<int>(i % 20));
        destroy(doomed[i]);
    }
}

void rtype::GameServer::explodeGunship(std::size_t entity)
{
    rengine::Vector2f const center = centerOf(entity);

    scheduleExplosion(center + rengine::Vector2f{-18.f, -12.f}, false);
    scheduleExplosion(center + rengine::Vector2f{16.f, 14.f}, false, 5);
    scheduleExplosion(center, true, 10);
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
