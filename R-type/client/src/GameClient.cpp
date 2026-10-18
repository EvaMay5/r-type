/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient.cpp
*/

#include <algorithm>
#include <iostream>
#include "GameClient.hpp"
#include "OnKeyReleased.hpp"
#include "PlayerShip.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"

namespace
{
    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    // How fast the clock offset follows a growing network delay, per snapshot.
    constexpr double CLOCK_DRIFT = 0.01;

    bool isKnownKind(rtype::protocol::EntityKind kind)
    {
        using rtype::protocol::EntityKind;
        return kind == EntityKind::Player || kind == EntityKind::Missile || kind == EntityKind::Enemy;
    }
}

rtype::GameClient::GameClient(rengine::Engine &engine) : _engine(engine)
{
    engine.getRegistry().registerComponent<PlayerShip>();

    // One row of player.gif per ship colour.
    for (std::size_t row = 0; row < SHIP_COLORS; ++row) {
        int y = static_cast<int>(row);
        _shipAnimations[row] = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
            {"idle",     rengine::AnimationClip(SHIP_W, SHIP_H, {{2, y}}, 0)},
            {"tiltUp",   rengine::AnimationClip(SHIP_W, SHIP_H, {{3, y}, {4, y}}, 300, false)},
            {"tiltDown", rengine::AnimationClip(SHIP_W, SHIP_H, {{1, y}, {0, y}}, 300, false)},
        });
    }
    _enemyAnimations = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    });

    // Shots are counted, not sent as "fire held": a lost Input then only
    // delays a shot, the next Input still carries it.
    engine.getEventBus().subscribe<rengine::OnKeyReleased>([this](rengine::OnKeyReleased const &e) {
        if (e.event.code == sf::Keyboard::Key::Space && _playerId)
            ++_shots;
    });
}

bool rtype::GameClient::connect(std::string const &host, std::string const &port)
{
    auto &net = _engine.getNetworkManager();

    if (!net.connect(host, port))
        return false;
    std::cout << "[Client] connecting to " << host << ":" << port << "..." << std::endl;
    net.send(protocol::encodeHello().bytes());
    _helloClock.restart();
    return true;
}

void rtype::GameClient::update()
{
    receive();
    if (!_playerId) {
        // UDP can drop packets: keep saying hello until the server answers.
        if (_helloClock.getElapsedTime().asSeconds() >= protocol::HELLO_INTERVAL) {
            _helloClock.restart();
            _engine.getNetworkManager().send(protocol::encodeHello().bytes());
        }
        return;
    }
    if (_lastPacket.getElapsedTime().asSeconds() > protocol::TIMEOUT) {
        std::cerr << "[Client] lost connection to the server" << std::endl;
        _engine.quit();
        return;
    }
    interpolate();
    sendInput();
}

void rtype::GameClient::disconnect()
{
    auto &net = _engine.getNetworkManager();

    // Tell the server right away instead of letting it wait for the timeout.
    if (!_playerId)
        return;
    net.send(protocol::encodeBye().bytes());
    net.update();
    _playerId.reset();
}

// --- Network --------------------------------------------------------------------

void rtype::GameClient::receive()
{
    auto &net = _engine.getNetworkManager();

    while (auto packet = net.pollPacket()) {
        rengine::PacketReader reader(packet->data);
        auto header = protocol::decodeHeader(reader);
        if (!header)
            continue;
        // A Reject can come from a server of another version: read it anyway.
        if (header->type == protocol::MsgType::Reject) {
            if (auto msg = protocol::decodeReject(reader))
                onReject(*msg);
            continue;
        }
        if (header->version != protocol::VERSION)
            continue;
        _lastPacket.restart();
        if (header->type == protocol::MsgType::Welcome) {
            if (auto msg = protocol::decodeWelcome(reader))
                onWelcome(*msg);
        } else if (header->type == protocol::MsgType::Snapshot && _playerId) {
            if (auto msg = protocol::decodeSnapshot(reader))
                onSnapshot(*msg);
        }
    }
}

void rtype::GameClient::sendInput()
{
    using Key = rengine::InputManager::Key;
    auto const &input = _engine.getInputManager();
    std::uint8_t buttons = 0;

    if (input.isKeyDown(Key::Up)) buttons |= protocol::Button::Up;
    if (input.isKeyDown(Key::Down)) buttons |= protocol::Button::Down;
    if (input.isKeyDown(Key::Left)) buttons |= protocol::Button::Left;
    if (input.isKeyDown(Key::Right)) buttons |= protocol::Button::Right;
    _engine.getNetworkManager().send(protocol::encode(protocol::InputMsg{++_inputSeq, buttons, _shots}).bytes());
}

void rtype::GameClient::onWelcome(protocol::WelcomeMsg const &msg)
{
    if (_playerId)
        return;
    _playerId = msg.playerId;
    _engine.getGraphicsManager().window().setTitle("R-Type - Player " + std::to_string(msg.playerId));
    std::cout << "[Client] joined as player " << int(msg.playerId) << std::endl;
}

void rtype::GameClient::onReject(protocol::RejectMsg const &msg)
{
    if (msg.reason == protocol::RejectReason::ServerFull)
        std::cerr << "[Client] rejected: the server is full" << std::endl;
    else if (msg.reason == protocol::RejectReason::VersionMismatch)
        std::cerr << "[Client] rejected: the server runs another protocol version" << std::endl;
    else
        std::cerr << "[Client] rejected by the server" << std::endl;
    _engine.quit();
}

void rtype::GameClient::onSnapshot(protocol::SnapshotMsg const &msg)
{
    // Late parts of an older snapshot would move entities back in time.
    if (msg.tick < _snapshotTick)
        return;
    if (msg.tick > _snapshotTick) {
        _snapshotTick = msg.tick;
        _partsReceived.assign(msg.partCount, false);
        _seen.clear();
    }
    if (msg.partCount != _partsReceived.size() || _partsReceived[msg.part])
        return;
    _partsReceived[msg.part] = true;
    syncClock(msg.time);
    for (auto const &state : msg.entities)
        applyState(state, msg.time);
    if (std::ranges::all_of(_partsReceived, [](bool received) { return received; }))
        markUnseen(msg.time);
}

// --- Interpolation --------------------------------------------------------------

double rtype::GameClient::now() const
{
    return _clock.getElapsedTime().asMicroseconds() / 1000.;
}

// The offset is measured through the network delay, which jitters. The
// smallest one comes from the fastest datagram, so it is taken at once, and
// bigger ones are only followed slowly: the render time then moves smoothly.
void rtype::GameClient::syncClock(std::uint32_t serverTime)
{
    double offset = now() - serverTime;

    if (!_clockOffset || offset < *_clockOffset)
        _clockOffset = offset;
    else
        *_clockOffset += (offset - *_clockOffset) * CLOCK_DRIFT;
}

void rtype::GameClient::applyState(protocol::EntityState const &state, std::uint32_t time)
{
    auto it = _entities.find(state.netId);

    if (it == _entities.end()) {
        if (!isKnownKind(state.kind))
            return;
        it = _entities.emplace(state.netId, Remote{state.kind, state.owner}).first;
    }
    _seen.insert(state.netId);
    auto &samples = it->second.samples;
    if (samples.empty() || time > samples.back().time)
        samples.push_back(Sample{time, {state.x, state.y}, state.vy});
}

// Entities missing from a complete snapshot are gone on the server at that
// time. They are removed once the render time gets there, not before, so
// they do not vanish while still drawn some distance from where they died.
void rtype::GameClient::markUnseen(std::uint32_t time)
{
    for (auto &[netId, remote] : _entities) {
        if (_seen.contains(netId))
            remote.removeAt.reset();
        else if (!remote.removeAt)
            remote.removeAt = time;
    }
}

void rtype::GameClient::interpolate()
{
    auto &r = _engine.getRegistry();

    if (!_clockOffset)
        return;
    double renderTime = now() - *_clockOffset - protocol::INTERPOLATION_DELAY_MS;
    for (auto it = _entities.begin(); it != _entities.end();) {
        Remote &remote = it->second;
        if (remote.removeAt && renderTime >= *remote.removeAt) {
            if (remote.entity)
                r.killEntity(r.entityFromIndex(*remote.entity));
            it = _entities.erase(it);
            continue;
        }
        ++it;
        // Not born yet at render time.
        if (remote.samples.empty() || renderTime < remote.samples.front().time)
            continue;
        // Keep the last sample before the render time, and the ones after it.
        while (remote.samples.size() >= 2 && remote.samples[1].time <= renderTime)
            remote.samples.pop_front();
        Sample const &from = remote.samples.front();
        sf::Vector2f position = from.position;
        // No later sample yet (lost or late snapshot): wait there rather than
        // guess, a guess would have to be taken back.
        if (remote.samples.size() >= 2) {
            Sample const &to = remote.samples[1];
            float t = static_cast<float>((renderTime - from.time) / (to.time - from.time));
            position += (to.position - from.position) * t;
        }

        if (!remote.entity)
            remote.entity = spawn(remote, position);
        auto &transform = r.getComponents<rengine::Transform>()[*remote.entity];
        if (transform)
            transform->position = position;
        if (remote.kind == protocol::EntityKind::Player) {
            auto &ship = r.getComponents<PlayerShip>()[*remote.entity];
            if (ship)
                ship->verticalSpeed = from.verticalSpeed;
        }
    }
}

// --- Entities -------------------------------------------------------------------

// No Velocity: PositionSystem would move the entity ahead of the server.
std::size_t rtype::GameClient::spawn(Remote const &remote, sf::Vector2f position)
{
    auto &r = _engine.getRegistry();
    auto &res = _engine.getRessourceManager();
    rengine::entity_t entity = r.spawnEntity();

    r.addComponent(entity, rengine::Transform(position.x, position.y));
    switch (remote.kind) {
    case protocol::EntityKind::Player:
        addAnimatedSprite(entity, res.getTexture("player.gif"), _shipAnimations[remote.owner % SHIP_COLORS], "idle");
        r.addComponent(entity, PlayerShip{});
        break;
    case protocol::EntityKind::Missile:
        r.addComponent(entity, rengine::Sprite(res.getTexture("missile.png")));
        _engine.getSoundManager().play({.buffer = res.getSoundBuffer("CMN.BD_00013.wav"), .volume = 20.f, .pitch = 1.2f});
        break;
    case protocol::EntityKind::Enemy:
        addAnimatedSprite(entity, res.getTexture("enemy.gif"), _enemyAnimations, "fly");
        break;
    }
    return entity;
}

void rtype::GameClient::addAnimatedSprite(rengine::entity_t entity, sf::Texture const &texture,
    std::shared_ptr<const rengine::AnimationSet> const &set, std::string const &clip)
{
    auto &r = _engine.getRegistry();
    rengine::Sprite sprite(texture);

    // DrawSystem runs before AnimationSystem: without a first frame, the
    // whole sheet would be drawn for one frame.
    sprite.textureRect = set->at(clip).frames.front();
    r.addComponent(entity, std::move(sprite));
    r.addComponent(entity, rengine::Animation(set, clip));
}
