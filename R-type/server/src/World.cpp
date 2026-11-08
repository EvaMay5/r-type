/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** World
*/

#include <algorithm>
#include <memory>
#include <stdexcept>
#include "World.hpp"
#include "Damages.hpp"
#include "DeathEvent.hpp"
#include "GameServer.hpp"
#include "HitBox.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Life.hpp"
#include "Lobby.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerControlSystem.hpp"
#include "PlayerInput.hpp"
#include "Projectile.hpp"
#include "SceneChanged.hpp"
#include "ScriptManager.hpp"
#include "ServerSceneBindings.hpp"
#include "SnapshotSystem.hpp"
#include "Team.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace {
    constexpr std::size_t PLAYER_TEAM = 1;
    constexpr std::size_t ENEMY_TEAM = 2;
}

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

    _engine.getRegistry().registerComponent<PlayerInput>();
    _engine.registerSystem(std::make_unique<PlayerControlSystem>(*this),
                           rengine::SystemStage::PreUpdate);
    _engine.registerSystem(std::make_unique<SnapshotSystem>(*this),
                           rengine::SystemStage::PostUpdate);
    _engine.getEventBus().subscribe<rengine::DeathEvent>(
        [this](rengine::DeathEvent const &e) { destroy(e.entity); });
    _engine.getEventBus().subscribe<rengine::SceneChanged>(
        [&lobby, roomId](rengine::SceneChanged const &) { lobby.onSceneChanged(roomId); });

    auto &lua = scripts.lua();
    lua.set_function("SpawnEnemyMissile", [this](float x, float y, float vx, float vy) {
        return spawnEnemyMissile(x, y, vx, vy);
    });
    lua.set_function("GetPlayerPositions", [this] { return sol::as_table(playerPositions()); });
    lua.set_function("Instantiate", [&scenes](std::string const &prefab, float x, float y) {
        auto const entity = scenes.instantiate(prefab, {{"Transform", {{"x", x}, {"y", y}}}});
        return entity ? sol::optional<std::size_t>(*entity) : sol::nullopt;
    });
    for (std::string const name : {"enemy", "boss"})
        if (!scripts.loadScript(name, name + ".lua"))
            throw std::runtime_error("cannot load script " + name);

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

void rtype::World::start(std::vector<std::pair<std::uint32_t, std::uint8_t>> const &members)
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
    scenes().emit(START_OUTCOME);
}

void rtype::World::stop()
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<rengine::NetworkIdentity>();

    for (std::size_t i = 0; i < ids.size(); ++i)
        if (ids[i])
            r.killEntity(r.entityFromIndex(i));
    _players.clear();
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
    Player const *player = findPlayer(clientId);
    auto &inputs = _engine.getRegistry().getComponents<PlayerInput>();

    if (!player || !player->ship || *player->ship >= inputs.size() || !inputs[*player->ship])
        return;
    auto &state = *inputs[*player->ship];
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

rtype::World::Player *rtype::World::findPlayer(std::uint32_t clientId)
{
    auto it = std::find_if(_players.begin(), _players.end(),
                           [clientId](Player const &p) { return p.clientId == clientId; });
    return it == _players.end() ? nullptr : &*it;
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
    auto const ship =
        scenes().instantiate("player", {{"Transform", {{"x", 10.f}, {"y", 80.f + slot * 80.f}}}},
                             false);

    if (!ship)
        return std::nullopt;
    return *ship;
}

std::size_t rtype::World::spawnMissile(float x, float y)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t missile = spawnReplicated(net::EntityType::PlayerMissile);

    r.addComponent(missile, rengine::Transform(x, y));
    r.addComponent(missile, rengine::Velocity(7, 0));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(1));
    r.addComponent(missile, rengine::Life(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
    r.addComponent(missile, rengine::Projectile());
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
