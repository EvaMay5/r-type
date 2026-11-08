/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#include <cmath>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include "GameClient.hpp"
#include "Interpolation.hpp"
#include "Movement.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "Sprite.hpp"
#include "Text.hpp"
#include "Transform.hpp"
#include "ResourceManager.hpp"
#include "SoundManager.hpp"
#include "GraphicsManager.hpp"
#include "NetworkManager.hpp"
#include "OnKeyPressed.hpp"
#include "SceneManager.hpp"

namespace {
    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    constexpr int SHIP_ROW = 1;
    constexpr double RENDER_DRIFT_CORRECTION = 0.02;
    constexpr std::size_t MAX_PENDING_INPUTS = 120;
    constexpr float MENU_TOP = 170.f;
    constexpr float MENU_ROW_HEIGHT = 26.f;
    constexpr float STATUS_Y = 415.f;
    constexpr int BOSS_W = 260;
    constexpr int BOSS_H = 140;
    constexpr float BOSS_SCALE = 0.75f;
    constexpr float BOSS_MISSILE_SCALE = 0.6f;

    std::vector<sf::IntRect> bossFrames()
    {
        std::vector<sf::IntRect> frames;
        std::vector<int> const order = {0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1};

        for (int i : order)
            frames.emplace_back(sf::Vector2i{2 + (i % 2) * 264, 3 + (i / 2) * 143},
                                sf::Vector2i{BOSS_W, BOSS_H});
        return frames;
    }
}

rtype::GameClient::GameClient(rengine::Engine &engine) :
    _engine(engine),
    _playerTexture(engine.getModule<rengine::ResourceManager>().loadTexture("player.gif")),
    _enemyTexture(engine.getModule<rengine::ResourceManager>().loadTexture("enemy.gif")),
    _missileTexture(engine.getModule<rengine::ResourceManager>().loadTexture("missile.png")),
    _bossTexture(engine.getModule<rengine::ResourceManager>().loadTexture("boss.gif")),
    _bossMissileTexture(
        engine.getModule<rengine::ResourceManager>().loadTexture("boss_missile.gif")),
    _shootSound(engine.getModule<rengine::ResourceManager>().loadSound("CMN.BD_00013.wav")),
    _font(engine.getModule<rengine::ResourceManager>().loadFont("fonts/r-type.otf")),
    _shipAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"idle", rengine::AnimationClip(SHIP_W, SHIP_H, {{2, SHIP_ROW}}, 0)},
        {"tiltUp",
         rengine::AnimationClip(SHIP_W, SHIP_H, {{3, SHIP_ROW}, {4, SHIP_ROW}}, 300, false)},
        {"tiltDown",
         rengine::AnimationClip(SHIP_W, SHIP_H, {{1, SHIP_ROW}, {0, SHIP_ROW}}, 300, false)},
    })),
    _enemyAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    })),
    _bossAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"idle", rengine::AnimationClip(bossFrames(), 120)},
    })),
    _bossMissileAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"spin", rengine::AnimationClip(
                     {{{1, 3}, {32, 28}}, {{35, 3}, {32, 28}}, {{69, 3}, {32, 28}}}, 80)},
    }))
{
    _engine.getEventBus().subscribe<rengine::OnKeyPressed>(
        [this](rengine::OnKeyPressed const &e) { onKey(e.event.code); });
    for (std::size_t i = 0; i < MENU_ROWS; ++i)
        _menuRows.push_back(spawnText(MENU_TOP + i * MENU_ROW_HEIGHT, 18));
    _statusRow = spawnText(STATUS_Y, 12);
    requestScene(MENU_SCENE);
}

std::size_t rtype::GameClient::spawnText(float y, int size)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();
    rengine::Text text("", _font, size);

    text.centered = true;
    text.zIndex = 10;
    r.addComponent(e, rengine::Transform(net::WORLD_WIDTH / 2.f, y));
    r.addComponent(e, std::move(text));
    return e;
}

void rtype::GameClient::onKey(sf::Keyboard::Key key)
{
    using Key = sf::Keyboard::Key;

    if (key == Key::F10)
        cycleColorblindMode();
    else if (key == Key::Escape && _room)
        leaveRoom();
    else if (key == Key::Escape)
        _engine.quit();
    else if (key == Key::Enter && inMenu())
        selectEntry();
    else if (key == Key::Enter)
        toggleReady();
    else if (key == Key::Up && inMenu())
        moveSelection(-1);
    else if (key == Key::Down && inMenu())
        moveSelection(1);
}

void rtype::GameClient::moveSelection(int delta)
{
    std::size_t const entries = _rooms.size() + 1;

    _selected = (_selected + entries + delta) % entries;
}

void rtype::GameClient::selectEntry()
{
    _leftRoom.reset();
    _banner.clear();
    if (_selected == 0)
        _request = net::encode(net::RoomCreatePacket{static_cast<std::uint8_t>(net::MAX_PLAYERS)});
    else
        _request = net::encode(net::RoomJoinPacket{_rooms[_selected - 1].roomId});
    _nextLobbyRequest = {};
}

void rtype::GameClient::leaveRoom()
{
    if (!_room)
        return;
    _leftRoom = _room->roomId;
    _engine.getModule<rengine::NetworkManager>().send(net::encode(net::PacketType::RoomLeave));
    resetWorld();
    _room.reset();
    _wantReady = false;
    _banner.clear();
    _nextLobbyRequest = {};
    requestScene(MENU_SCENE);
}

void rtype::GameClient::updateMenu()
{
    auto &texts = _engine.getRegistry().getComponents<rengine::Text>();
    std::size_t const entries = _rooms.size() + 1;
    std::size_t const first = _selected >= MENU_ROWS ? _selected - MENU_ROWS + 1 : 0;

    for (std::size_t row = 0; row < MENU_ROWS; ++row) {
        auto &text = *texts[_menuRows[row]];
        std::size_t const index = first + row;
        text.visible = inMenu() && index < entries;
        if (!text.visible)
            continue;
        std::ostringstream line;
        bool joinable = true;
        if (index == 0) {
            line << "Create a room";
        } else {
            auto const &room = _rooms[index - 1];
            bool const full = room.players >= room.maxPlayers;
            joinable = room.phase == net::RoomPhase::Waiting && !full;
            line << "Room " << room.roomId << "   " << int(room.players) << "/"
                 << int(room.maxPlayers) << "   "
                 << (room.phase == net::RoomPhase::InGame ? "in game"
                     : full                               ? "full"
                                                          : "waiting");
        }
        bool const selected = index == _selected;
        text.str = line.str();
        text.color = selected   ? sf::Color::Yellow
                     : joinable ? sf::Color::White
                                : sf::Color(140, 140, 140);
    }
    auto &status = *texts[_statusRow];
    status.visible = !isPlaying();
    status.str = statusText();
}

void rtype::GameClient::cycleColorblindMode()
{
    using Mode = rengine::ColorBlindMode;
    auto &graphics = _engine.getModule<rengine::GraphicsManager>();
    Mode next = Mode::None;

    switch (graphics.getColorblindMode()) {
    case Mode::None:
        next = Mode::PROTANOPIA;
        break;
    case Mode::PROTANOPIA:
        next = Mode::DEUTERANOPIA;
        break;
    case Mode::DEUTERANOPIA:
        next = Mode::TRITANOPIA;
        break;
    case Mode::TRITANOPIA:
        next = Mode::None;
        break;
    }
    graphics.setColorblindMode(next);
    printColorblindMode();
}

void rtype::GameClient::printColorblindMode()
{
    using Mode = rengine::ColorBlindMode;
    auto const &graphics = _engine.getModule<rengine::GraphicsManager>();
    std::string_view name = "none";

    switch (graphics.getColorblindMode()) {
    case Mode::None:
        name = "none";
        break;
    case Mode::PROTANOPIA:
        name = "protanopia";
        break;
    case Mode::DEUTERANOPIA:
        name = "deuteranopia";
        break;
    case Mode::TRITANOPIA:
        name = "tritanopia";
        break;
    }
    std::cout << "Colorblind filter: " << name << std::endl;
}

void rtype::GameClient::requestScene(std::string const &name)
{
    if (name.empty() || name == _scene)
        return;
    _scene = name;
    _engine.getModule<rengine::SceneManager>().changeScene(name);
}

void rtype::GameClient::onWelcome(std::uint32_t clientId)
{
    if (!_clientId)
        std::cout << "[Client] connected as client " << clientId << std::endl;
    _clientId = clientId;
    touch();
}

void rtype::GameClient::resetConnection()
{
    resetWorld();
    _clientId.reset();
    _room.reset();
    _wantReady = false;
    _rooms.clear();
    _selected = 0;
    _request.reset();
    _leftRoom.reset();
    requestScene(MENU_SCENE);
}

void rtype::GameClient::resetWorld()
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

void rtype::GameClient::onRoomList(net::RoomListPacket const &list)
{
    if (_room)
        return;
    _rooms = list.rooms;
    _selected = std::min(_selected, _rooms.size());
}

void rtype::GameClient::onRoomState(net::RoomStatePacket const &state)
{
    if (_leftRoom == state.roomId) {
        _engine.getModule<rengine::NetworkManager>().send(net::encode(net::PacketType::RoomLeave));
        return;
    }
    auto const me =
        std::find_if(state.members.begin(), state.members.end(),
                     [this](net::RoomMember const &m) { return m.clientId == _clientId; });
    if (me == state.members.end())
        return;
    bool const wasPlaying = _room && _room->phase == net::RoomPhase::InGame;

    if (!_room)
        _banner.clear();
    _room = state;
    _request.reset();
    requestScene(state.scene);
    if (state.phase == net::RoomPhase::InGame && me->shipNetId != 0 &&
        _localNetId != me->shipNetId) {
        resetWorld();
        _localNetId = me->shipNetId;
    } else if (state.phase == net::RoomPhase::Waiting && wasPlaying) {
        std::cout << "[Client] game over" << std::endl;
        resetWorld();
        _wantReady = false;
    }
}

void rtype::GameClient::onRoomError(net::RoomErrorPacket const &error)
{
    _request.reset();
    switch (error.code) {
    case net::RoomErrorCode::RoomNotFound:
        _banner = "this room does not exist anymore";
        break;
    case net::RoomErrorCode::RoomFull:
        _banner = "this room is full";
        break;
    case net::RoomErrorCode::GameInProgress:
        _banner = "a game is in progress in this room";
        break;
    case net::RoomErrorCode::TooManyRooms:
        _banner = "the server cannot host more rooms";
        break;
    default:
        _banner = "lobby error";
        break;
    }
}

void rtype::GameClient::toggleReady()
{
    if (!_room || _room->phase != net::RoomPhase::Waiting)
        return;
    _wantReady = !_wantReady;
    _nextLobbyRequest = {};
}

void rtype::GameClient::updateLobby()
{
    auto const now = Clock::now();

    updateTitle();
    updateMenu();
    if (!isConnected() || now < _nextLobbyRequest)
        return;
    _nextLobbyRequest = now + LOBBY_RETRY;
    auto &network = _engine.getModule<rengine::NetworkManager>();
    if (!_room && _request)
        network.send(*_request);
    if (!_room)
        network.send(net::encode(net::PacketType::RoomListRequest));
    else if (_room->phase == net::RoomPhase::Waiting)
        network.send(net::encode(net::ReadyPacket{_wantReady}));
}

std::string rtype::GameClient::statusText() const
{
    std::ostringstream status;

    if (!isConnected()) {
        status << "connecting to the server...";
    } else if (!_room) {
        status << (_request ? "joining..." : "up and down to choose, enter to select, esc to quit");
    } else if (_room->phase == net::RoomPhase::Waiting) {
        std::size_t ready = 0;
        for (auto const &m : _room->members)
            ready += m.ready;
        status << "room " << _room->roomId << ", " << _room->members.size() << "/"
               << int(_room->maxPlayers) << " players, " << ready << " ready.   enter to "
               << (_wantReady ? "cancel" : "get ready") << ", esc to leave";
    } else {
        status << "in game" << (_localShip ? "" : ", destroyed") << ".   esc to leave";
    }
    if (!_banner.empty())
        status << ".   " << _banner;
    return status.str();
}

void rtype::GameClient::updateTitle()
{
    std::string const title = "R-Type | " + statusText();

    if (title != _title) {
        _title = title;
        _engine.getModule<rengine::GraphicsManager>().setTitle(_title);
    }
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
    if (!_localNetId)
        return;
    if (_lastSnapshotTick && static_cast<std::int32_t>(snapshot.tick - *_lastSnapshotTick) <= 0)
        return;
    _lastSnapshotTick = snapshot.tick;

    double const time = snapshot.tick / static_cast<double>(net::TICK_RATE);
    std::unordered_set<std::uint32_t> seen;

    _latestServerTime = time;
    if (!_renderTime || std::abs(*_renderTime - (time - INTERPOLATION_DELAY)) > RENDER_RESYNC)
        _renderTime = time - INTERPOLATION_DELAY;
    for (auto const &state : snapshot.entities) {
        rengine::Vector2f const position{state.x, state.y};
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

void rtype::GameClient::reconcile(rengine::Vector2f server, std::uint32_t ackInput)
{
    while (!_pendingInputs.empty() &&
           static_cast<std::int32_t>(_pendingInputs.front().first - ackInput) <= 0)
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
        rengine::Vector2f position = samples.front().position;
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

rengine::Vector2f rtype::GameClient::area() const
{
    return _engine.getConfig().worldSize;
}

void rtype::GameClient::moveEntity(std::size_t entity, rengine::Vector2f position)
{
    auto &interpolations = _engine.getRegistry().getComponents<rengine::Interpolation>();

    if (entity >= interpolations.size() || !interpolations[entity])
        return;
    interpolations[entity]->from = interpolations[entity]->to;
    interpolations[entity]->to = position;
}

void rtype::GameClient::killEntity(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    r.killEntity(r.entityFromIndex(entity));
}

std::size_t rtype::GameClient::spawn(std::uint32_t netId, net::EntityType type,
                                     rengine::Vector2f position)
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
        _engine.getModule<rengine::SoundManager>().play(
            {.sound = _shootSound, .volume = 20.f, .pitch = 1.2f});
        break;
    case net::EntityType::EnemyMissile:
        r.addComponent(e, rengine::Sprite(_missileTexture));
        break;
    case net::EntityType::Boss:
        r.getComponents<rengine::Transform>()[e]->scale = {BOSS_SCALE, BOSS_SCALE};
        r.addComponent(e, rengine::Sprite(_bossTexture));
        r.addComponent(e, rengine::Animation(_bossAnimations, "idle"));
        break;
    case net::EntityType::BossMissile:
        r.getComponents<rengine::Transform>()[e]->scale = {BOSS_MISSILE_SCALE, BOSS_MISSILE_SCALE};
        r.addComponent(e, rengine::Sprite(_bossMissileTexture));
        r.addComponent(e, rengine::Animation(_bossMissileAnimations, "spin"));
        break;
    default:
        r.addComponent(e, rengine::Sprite(rengine::ResourceManager::DEFAULT_TEXTURE));
        break;
    }
    return e;
}
