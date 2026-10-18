/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameServer.cpp
*/

#include <iostream>
#include <vector>
#include "GameServer.hpp"
#include "Damages.hpp"
#include "DeathEvent.hpp"
#include "HitBox.hpp"
#include "KeepInWindow.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Life.hpp"
#include "Replicated.hpp"
#include "Team.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace
{
    constexpr float SHIP_W = 33;
    constexpr float SHIP_H = 17;
    constexpr float SHIP_SPEED = 2;
    constexpr float MISSILE_SPEED = 7;
    constexpr float ENEMY_SPEED = 2;
    constexpr float WAVE_INTERVAL = 4.f;
    constexpr float OFFSCREEN_MARGIN = 100;
    // A client cannot fire more than this per Input, whatever its counter says.
    constexpr std::uint8_t MAX_SHOTS_PER_INPUT = 5;

    constexpr int PLAYER_TEAM = 1;
    constexpr int ENEMY_TEAM = 2;
}

rtype::GameServer::GameServer(rengine::Engine &engine) : _engine(engine)
{
    engine.getRegistry().registerComponent<Replicated>();
    engine.getEventBus().subscribe<rengine::DeathEvent>([this](rengine::DeathEvent const &e) {
        destroy(e.entity);
    });
}

bool rtype::GameServer::start(std::uint16_t port)
{
    if (!_engine.getNetworkManager().host(port))
        return false;
    std::cout << "[Server] listening on port " << port << std::endl;
    return true;
}

void rtype::GameServer::update()
{
    receive();
    dropTimedOutClients();
    applyInputs();
    spawnWaves();
    removeOffscreenEnemies();
    broadcastSnapshot();
}

// --- Network in -----------------------------------------------------------------

void rtype::GameServer::receive()
{
    auto &net = _engine.getNetworkManager();

    while (auto packet = net.pollPacket()) {
        rengine::PacketReader reader(packet->data);
        auto header = protocol::decodeHeader(reader);
        if (!header)
            continue;
        if (header->type == protocol::MsgType::Hello) {
            onHello(packet->sender, header->version);
            continue;
        }
        auto it = _clients.find(packet->sender);
        if (it == _clients.end() || header->version != protocol::VERSION)
            continue;
        it->second.lastSeen.restart();
        if (header->type == protocol::MsgType::Input) {
            if (auto input = protocol::decodeInput(reader))
                onInput(it->second, *input);
        } else if (header->type == protocol::MsgType::Bye) {
            removeClient(it);
        }
    }
}

void rtype::GameServer::onHello(rengine::udp::endpoint const &sender, std::uint8_t version)
{
    auto &net = _engine.getNetworkManager();

    if (version != protocol::VERSION) {
        net.sendTo(protocol::encode(protocol::RejectMsg{protocol::RejectReason::VersionMismatch}).bytes(), sender);
        return;
    }
    auto it = _clients.find(sender);
    if (it == _clients.end()) {
        auto playerId = freePlayerId();
        if (!playerId) {
            net.sendTo(protocol::encode(protocol::RejectMsg{protocol::RejectReason::ServerFull}).bytes(), sender);
            return;
        }
        it = _clients.emplace(sender, Client{*playerId, spawnShip(*playerId)}).first;
        std::cout << "[Server] player " << int(*playerId) << " joined from " << sender << std::endl;
    }
    it->second.lastSeen.restart();
    // Sent again on every Hello, in case the previous Welcome was lost.
    net.sendTo(protocol::encode(protocol::WelcomeMsg{it->second.playerId}).bytes(), sender);
}

void rtype::GameServer::onInput(Client &client, protocol::InputMsg const &input)
{
    // UDP can reorder datagrams: an older Input must not undo a newer one.
    if (input.seq <= client.lastSeq)
        return;
    client.lastSeq = input.seq;
    client.buttons = input.buttons;

    std::uint8_t newShots = input.shots - client.shots;
    client.shots = input.shots;
    if (!client.ship)
        return;
    for (std::uint8_t i = 0; i < newShots && i < MAX_SHOTS_PER_INPUT; ++i)
        spawnMissile(client);
}

rtype::GameServer::ClientMap::iterator rtype::GameServer::removeClient(ClientMap::iterator it)
{
    std::cout << "[Server] player " << int(it->second.playerId) << " left" << std::endl;
    if (it->second.ship)
        destroy(*it->second.ship);
    return _clients.erase(it);
}

void rtype::GameServer::dropTimedOutClients()
{
    for (auto it = _clients.begin(); it != _clients.end();) {
        if (it->second.lastSeen.getElapsedTime().asSeconds() > protocol::TIMEOUT)
            it = removeClient(it);
        else
            ++it;
    }
}

// --- Simulation -----------------------------------------------------------------

void rtype::GameServer::applyInputs()
{
    auto &velocities = _engine.getRegistry().getComponents<rengine::Velocity>();

    for (auto const &[_, client] : _clients) {
        if (!client.ship || *client.ship >= velocities.size() || !velocities[*client.ship])
            continue;
        auto &velocity = *velocities[*client.ship];
        velocity.x = 0;
        velocity.y = 0;
        if (client.buttons & protocol::Button::Left) velocity.x = -SHIP_SPEED;
        if (client.buttons & protocol::Button::Right) velocity.x = SHIP_SPEED;
        if (client.buttons & protocol::Button::Up) velocity.y = -SHIP_SPEED;
        if (client.buttons & protocol::Button::Down) velocity.y = SHIP_SPEED;
    }
}

void rtype::GameServer::spawnWaves()
{
    if (_clients.empty() || _waveClock.getElapsedTime().asSeconds() < WAVE_INTERVAL)
        return;
    _waveClock.restart();
    float width = static_cast<float>(_engine.getConfig().width);
    for (int i = 0; i < 3; ++i)
        spawnEnemy(width + i * 80, 100 + i * 100);
}

// KillWhenOutOfWindow would kill enemies as soon as they spawn on the right,
// so the ones that went past the left edge are removed here.
void rtype::GameServer::removeOffscreenEnemies()
{
    auto &r = _engine.getRegistry();
    auto const &replicated = r.getComponents<Replicated>();
    auto const &transforms = r.getComponents<rengine::Transform>();
    std::vector<std::size_t> gone;

    for (std::size_t i = 0; i < replicated.size() && i < transforms.size(); ++i) {
        if (replicated[i] && transforms[i] && replicated[i]->kind == protocol::EntityKind::Enemy
            && transforms[i]->position.x < -OFFSCREEN_MARGIN)
            gone.push_back(i);
    }
    for (std::size_t entity : gone)
        destroy(entity);
}

// --- Network out ----------------------------------------------------------------

void rtype::GameServer::broadcastSnapshot()
{
    auto &r = _engine.getRegistry();
    auto &net = _engine.getNetworkManager();
    auto const &replicated = r.getComponents<Replicated>();
    auto const &transforms = r.getComponents<rengine::Transform>();
    auto const &velocities = r.getComponents<rengine::Velocity>();
    std::vector<protocol::EntityState> states;

    ++_tick;
    if (_clients.empty())
        return;
    for (std::size_t i = 0; i < replicated.size() && i < transforms.size(); ++i) {
        if (!replicated[i] || !transforms[i])
            continue;
        protocol::EntityState state{replicated[i]->netId, replicated[i]->kind, replicated[i]->owner,
            transforms[i]->position.x, transforms[i]->position.y, 0, 0};
        if (i < velocities.size() && velocities[i]) {
            state.vx = velocities[i]->x;
            state.vy = velocities[i]->y;
        }
        states.push_back(state);
    }
    for (auto const &part : protocol::encodeSnapshot(_tick, _clock.getElapsedTime().asMilliseconds(), states))
        for (auto const &[endpoint, _] : _clients)
            net.sendTo(part.bytes(), endpoint);
}

// --- Entities -------------------------------------------------------------------

std::optional<std::uint8_t> rtype::GameServer::freePlayerId() const
{
    for (std::uint8_t id = 1; id <= protocol::MAX_PLAYERS; ++id) {
        bool taken = false;
        for (auto const &[_, client] : _clients)
            taken = taken || client.playerId == id;
        if (!taken)
            return id;
    }
    return std::nullopt;
}

rengine::entity_t rtype::GameServer::spawnReplicated(protocol::EntityKind kind, std::uint8_t owner)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t entity = r.spawnEntity();

    r.addComponent(entity, Replicated{_nextNetId++, kind, owner});
    return entity;
}

std::size_t rtype::GameServer::spawnShip(std::uint8_t playerId)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t ship = spawnReplicated(protocol::EntityKind::Player, playerId);

    r.addComponent(ship, rengine::HitBox(34, 18));
    r.addComponent(ship, rengine::Transform(10, 100 + (playerId - 1) * 80));
    r.addComponent(ship, rengine::Velocity());
    r.addComponent(ship, rengine::Life(3));
    r.addComponent(ship, rengine::Team(PLAYER_TEAM));
    r.addComponent(ship, rengine::KeepInWindow());
    return ship;
}

void rtype::GameServer::spawnMissile(Client const &client)
{
    auto &r = _engine.getRegistry();
    auto const &transforms = r.getComponents<rengine::Transform>();

    if (*client.ship >= transforms.size() || !transforms[*client.ship])
        return;
    sf::Vector2f position = transforms[*client.ship]->position;
    rengine::entity_t missile = spawnReplicated(protocol::EntityKind::Missile, client.playerId);

    r.addComponent(missile, rengine::Transform(position.x + SHIP_W, position.y + SHIP_H / 2));
    r.addComponent(missile, rengine::Velocity(MISSILE_SPEED, 0));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(1));
    r.addComponent(missile, rengine::Team(PLAYER_TEAM));
    r.addComponent(missile, rengine::KillWhenOutOfWindow());
}

void rtype::GameServer::spawnEnemy(float x, float y)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t enemy = spawnReplicated(protocol::EntityKind::Enemy, 0);

    r.addComponent(enemy, rengine::Transform(x, y));
    r.addComponent(enemy, rengine::Velocity(-ENEMY_SPEED, 0));
    r.addComponent(enemy, rengine::Damages(3));
    r.addComponent(enemy, rengine::Life(3));
    r.addComponent(enemy, rengine::HitBox(36, 36));
    r.addComponent(enemy, rengine::Team(ENEMY_TEAM));
}

// Several DeathEvents can name the same entity in one frame (two collisions,
// or a collision and leaving the window): only the first one kills it, so the
// index is not pushed twice into the registry's free list.
void rtype::GameServer::destroy(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &replicated = r.getComponents<Replicated>();

    if (entity >= replicated.size() || !replicated[entity])
        return;
    for (auto &[_, client] : _clients) {
        if (client.ship == entity)
            client.ship.reset();
    }
    r.killEntity(r.entityFromIndex(entity));
}
