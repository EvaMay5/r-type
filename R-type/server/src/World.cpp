/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** World
*/

#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include "World.hpp"
#include "Charge.hpp"
#include "Damages.hpp"
#include "DeathEvent.hpp"
#include "EffectSystem.hpp"
#include "GameServer.hpp"
#include "HitBox.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Life.hpp"
#include "Lifetime.hpp"
#include "Lobby.hpp"
#include "NetState.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerControlSystem.hpp"
#include "PlayerInput.hpp"
#include "PowerUp.hpp"
#include "PowerUpSystem.hpp"
#include "Projectile.hpp"
#include "SceneChanged.hpp"
#include "ScriptManager.hpp"
#include "ServerSceneBindings.hpp"
#include "ServerScriptBindings.hpp"
#include "ShipUpgrades.hpp"
#include "SnapshotSystem.hpp"
#include "Team.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

rtype::World::World(GameServer &server, Lobby &lobby, std::uint16_t roomId) :
    _server(server),
    _roomId(roomId),
    _engine({
        .tickRate = net::TICK_RATE,
        .worldSize = {net::WORLD_WIDTH, net::WORLD_HEIGHT},
    })
{
    auto &scripts = _engine.addModule<rengine::ScriptManager>("assets/scripts");
    auto &scenes =
        _engine.addModule<rengine::SceneManager>("assets/scenes/server", "assets/prefabs/server");
    auto &r = _engine.getRegistry();

    r.registerComponent<PlayerInput>();
    r.registerComponent<NetState>();
    r.registerComponent<Lifetime>();
    r.registerComponent<PowerUp>();
    r.registerComponent<ShipUpgrades>();
    _engine.registerSystem(std::make_unique<PlayerControlSystem>(*this),
                           rengine::SystemStage::PreUpdate);
    _engine.registerSystem(std::make_unique<EffectSystem>(*this), rengine::SystemStage::PostUpdate);
    _engine.registerSystem(std::make_unique<PowerUpSystem>(*this),
                           rengine::SystemStage::PostUpdate);
    _engine.registerSystem(std::make_unique<SnapshotSystem>(*this),
                           rengine::SystemStage::PostUpdate);
    _engine.getEventBus().subscribe<rengine::DeathEvent>(
        [this](rengine::DeathEvent const &e) { onDeath(e.entity); });
    _engine.getEventBus().subscribe<rengine::SceneChanged>(
        [&lobby, roomId](rengine::SceneChanged const &) { lobby.onSceneChanged(roomId); });

    registerServerScriptBindings(scripts, scenes, *this);
    if (!loadAllScripts(scripts))
        throw std::runtime_error("cannot load the server scripts");
    registerServerSceneBindings(scenes, *this, lobby, roomId);
    scenes.changeScene(LOBBY_SCENE);
}

rengine::SceneManager &rtype::World::scenes()
{
    return _engine.getModule<rengine::SceneManager>();
}

void rtype::World::step()
{
    _engine.step();
}

void rtype::World::start(std::vector<std::pair<std::uint32_t, std::uint8_t>> const &members,
                         std::uint8_t level)
{
    auto const &ids = _engine.getRegistry().getComponents<rengine::NetworkIdentity>();

    _players.clear();
    for (auto const &[clientId, slot] : members) {
        Player player{.clientId = clientId, .ship = spawnShip(slot)};
        if (player.ship)
            player.shipNetId = ids[*player.ship]->netId;
        else
            std::cerr << "[Room " << _roomId << "] cannot spawn the ship of client " << clientId
                      << std::endl;
        _players.push_back(player);
    }
    _playing = true;
    scenes().emit(START_OUTCOME_PREFIX + std::to_string(level));
}

void rtype::World::stop()
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();

    for (std::size_t i = 0; i < ids.size(); ++i)
        if (ids[i])
            r.killEntity(r.entityFromIndex(i));
    _players.clear();
    _explosions.clear();
    _enemyKillSites.clear();
    _playing = false;
}

void rtype::World::removePlayer(std::uint32_t clientId)
{
    auto it = std::find_if(_players.begin(), _players.end(),
                           [clientId](Player const &p) { return p.clientId == clientId; });

    if (it == _players.end())
        return;
    if (it->ship)
        destroy(*it->ship);
    _players.erase(it);
}

void rtype::World::pushInput(std::uint32_t clientId, net::InputPacket const &input)
{
    auto const player = findPlayer(clientId);
    auto &inputs = _engine.getRegistry().getComponents<PlayerInput>();

    if (!player || !player->get().ship)
        return;
    std::size_t const ship = *player->get().ship;
    if (ship >= inputs.size() || !inputs[ship])
        return;
    auto &state = *inputs[ship];
    state.queue.emplace_back(input.sequence, input.keys);
    while (state.queue.size() > PlayerInput::MAX_QUEUED)
        state.queue.pop_front();
}

std::uint32_t rtype::World::shipNetId(std::uint32_t clientId) const
{
    auto it = std::find_if(_players.begin(), _players.end(),
                           [clientId](Player const &p) { return p.clientId == clientId; });
    return it == _players.end() ? 0 : it->shipNetId;
}

std::string rtype::World::scene()
{
    return scenes().current().value_or("");
}

std::optional<std::reference_wrapper<rtype::World::Player>>
rtype::World::findPlayer(std::uint32_t clientId)
{
    auto it = std::find_if(_players.begin(), _players.end(),
                           [clientId](Player const &p) { return p.clientId == clientId; });
    if (it == _players.end())
        return std::nullopt;
    return std::ref(*it);
}

rengine::entity_t rtype::World::spawnReplicated(net::EntityType type)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::NetworkIdentity(allocateNetId(), static_cast<std::uint8_t>(type)));
    return e;
}

std::optional<std::size_t> rtype::World::spawnShip(std::size_t slot)
{
    auto const ship = scenes().instantiate(
        "player", {{"Transform", {{"x", 10.f}, {"y", 80.f + slot * 80.f}}}}, false);

    if (!ship)
        return std::nullopt;
    auto &r = _engine.getRegistry();
    r.addComponent(r.entityFromIndex(*ship), NetState{.value = static_cast<std::uint8_t>(slot)});
    r.addComponent(r.entityFromIndex(*ship), ShipUpgrades{});
    return *ship;
}

std::size_t rtype::World::spawnMissile(float x, float y, int damage)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t missile = spawnReplicated(net::EntityType::PlayerMissile);

    r.addComponent(missile, rengine::Transform(x, y));
    r.addComponent(missile, rengine::Velocity(7, 0));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(damage));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    scenes().track(missile);
    return missile;
}

std::size_t rtype::World::spawnChargedMissile(float x, float y, std::uint8_t level, int bonusDamage)
{
    auto &r = _engine.getRegistry();
    auto const &spec = charge::beam(level);
    rengine::entity_t missile = spawnReplicated(net::EntityType::ChargedMissile);

    r.addComponent(missile, rengine::Transform(x, y - spec.height / 2.f));
    r.addComponent(missile, rengine::Velocity(charge::BEAM_SPEED, 0));
    r.addComponent(missile, rengine::HitBox(spec.width, spec.height));
    r.addComponent(missile, rengine::Damages(spec.damage + bonusDamage));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    r.addComponent(missile, NetState{.value = level});
    scenes().track(missile);
    return missile;
}

std::size_t rtype::World::spawnEnemyMissile(float x, float y, float vx, float vy)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t missile = spawnReplicated(net::EntityType::EnemyMissile);

    r.addComponent(missile, rengine::Transform(x, y));
    r.addComponent(missile, rengine::Velocity(vx, vy));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(3));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(ENEMY_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
    scenes().track(missile);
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
        case EntityType::WarshipPod:
            return ProjectileSpec{{27.f, 24.f}, {16.f, 12.f}, 1};
        default:
            return std::nullopt;
        }
    }

    bool isBoss(rtype::net::EntityType type)
    {
        using rtype::net::EntityType;
        return type == EntityType::Boss || type == EntityType::BioBoss ||
               type == EntityType::Warship;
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
        case EntityType::WarshipPod:
            return true;
        default:
            return false;
        }
    }
}

std::optional<std::size_t> rtype::World::spawnProjectile(net::EntityType type, float x, float y,
                                                         float vx, float vy)
{
    auto const spec = projectileSpec(type);
    if (!spec)
        return std::nullopt;
    auto &r = _engine.getRegistry();
    rengine::entity_t projectile = spawnReplicated(type);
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
    scenes().track(projectile);
    return projectile;
}

std::size_t rtype::World::spawnPowerUp(net::PowerUpKind kind, rengine::Vector2f center)
{
    constexpr float SIZE = 24.f;
    constexpr float DRIFT_SPEED = -1.5f;
    auto &r = _engine.getRegistry();
    rengine::entity_t powerUp = spawnReplicated(net::EntityType::PowerUp);

    r.addComponent(powerUp, rengine::Transform(center.x - SIZE / 2.f, center.y - SIZE / 2.f));
    r.addComponent(powerUp, rengine::Velocity(DRIFT_SPEED, 0));
    r.addComponent(powerUp, rengine::HitBox(SIZE, SIZE));
    r.addComponent(powerUp, rengine::KillWhenOutOfWindow());
    r.addComponent(powerUp, PowerUp{.kind = kind});
    r.addComponent(powerUp, NetState{.value = static_cast<std::uint8_t>(kind)});
    scenes().track(powerUp);
    return powerUp;
}

std::vector<rengine::Vector2f> rtype::World::playerCenters()
{
    std::vector<rengine::Vector2f> centers;

    for (auto const &player : _players)
        if (player.ship)
            centers.push_back(centerOf(*player.ship));
    return centers;
}

rengine::Vector2f rtype::World::centerOf(std::size_t entity)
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

void rtype::World::scheduleExplosion(rengine::Vector2f center, bool big, int delay)
{
    _explosions.push_back({center, big, delay});
}

void rtype::World::updateScheduledEffects()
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

void rtype::World::spawnExplosion(rengine::Vector2f center, bool big)
{
    auto &r = _engine.getRegistry();
    auto const type = big ? net::EntityType::BigExplosion : net::EntityType::Explosion;
    float const size = big ? 64.f : 32.f;
    rengine::entity_t explosion = spawnReplicated(type);

    r.addComponent(explosion, rengine::Transform(center.x - size / 2.f, center.y - size / 2.f));
    r.addComponent(explosion, Lifetime{.ticks = big ? 30 : 24});
    scenes().track(explosion);
}

void rtype::World::onDeath(std::size_t entity)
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

void rtype::World::explodeBoss(std::size_t entity)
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

void rtype::World::explodeGunship(std::size_t entity)
{
    rengine::Vector2f const center = centerOf(entity);

    scheduleExplosion(center + rengine::Vector2f{-18.f, -12.f}, false);
    scheduleExplosion(center + rengine::Vector2f{16.f, 14.f}, false, 5);
    scheduleExplosion(center, true, 10);
}

std::vector<rengine::Vector2f> rtype::World::playerPositions()
{
    auto const &transforms = _engine.getRegistry().getComponents<rengine::Transform>();
    std::vector<rengine::Vector2f> positions;

    for (auto const &player : _players)
        if (player.ship && *player.ship < transforms.size() && transforms[*player.ship])
            positions.push_back(transforms[*player.ship]->position);
    return positions;
}

void rtype::World::destroy(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();

    if (entity >= ids.size() || !ids[entity])
        return;
    for (auto &player : _players)
        if (player.ship == entity)
            player.ship.reset();
    r.killEntity(r.entityFromIndex(entity));
}
