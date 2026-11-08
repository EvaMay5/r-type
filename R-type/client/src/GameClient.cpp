/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#include <array>
#include <cmath>
#include <vector>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include "GameClient.hpp"
#include "BossVisual.hpp"
#include "HitFlash.hpp"
#include "Interpolation.hpp"
#include "Movement.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "Sprite.hpp"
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

    // boss.gif: 4 columns x 9 rows of 155x204 frames, the chest opens from row 0 to row 8.
    constexpr int BOSS_W = 155;
    constexpr int BOSS_H = 204;
    constexpr std::array<int, 4> BOSS_COLUMNS = {27, 189, 351, 513};
    constexpr std::array<int, 9> BOSS_ROWS = {2, 217, 430, 644, 861, 1073, 1285, 1498, 1711};
    constexpr int BOSS_OPEN_FRAME_MS = 80;

    // Health bar: a red bar of effects.gif stretched over the top of the screen.
    constexpr sf::IntRect BAR_RECT({1, 41}, {48, 4});
    constexpr float BAR_WIDTH = 300.f;
    constexpr float BAR_Y = 8.f;
    constexpr int HUD_Z = 100;

    sf::IntRect bossFrame(int column, int row)
    {
        return {{BOSS_COLUMNS[column], BOSS_ROWS[row]}, {BOSS_W, BOSS_H}};
    }

    rengine::AnimationSet bossAnimations()
    {
        std::vector<sf::IntRect> idle;
        std::vector<sf::IntRect> open;
        std::vector<sf::IntRect> close;
        std::vector<sf::IntRect> const openIdle = {bossFrame(0, 8), bossFrame(1, 8),
                                                   bossFrame(2, 8), bossFrame(3, 8),
                                                   bossFrame(2, 8), bossFrame(1, 8)};

        for (int column = 0; column < 4; ++column)
            idle.push_back(bossFrame(column, 0));
        for (int row = 1; row < static_cast<int>(BOSS_ROWS.size()); ++row)
            open.push_back(bossFrame(0, row));
        for (int row = static_cast<int>(BOSS_ROWS.size()) - 2; row >= 0; --row)
            close.push_back(bossFrame(0, row));
        return {
            {"idle", rengine::AnimationClip(idle, 160)},
            {"open", rengine::AnimationClip(open, BOSS_OPEN_FRAME_MS, false)},
            {"openIdle", rengine::AnimationClip(openIdle, 90)},
            {"close", rengine::AnimationClip(close, BOSS_OPEN_FRAME_MS, false)},
        };
    }

    rengine::AnimationSet orbAnimations()
    {
        std::vector<sf::IntRect> frames;
        for (int i = 0; i < 9; ++i)
            frames.emplace_back(sf::Vector2i{508 + 18 * i, 2045}, sf::Vector2i{16, 16});
        return {{"spin", rengine::AnimationClip(frames, 50)}};
    }

    rengine::AnimationSet spinnerAnimations()
    {
        std::vector<sf::IntRect> frames;
        for (int x : {576, 599, 623, 646})
            frames.emplace_back(sf::Vector2i{x, 2063}, sf::Vector2i{22, 21});
        return {{"spin", rengine::AnimationClip(frames, 70)}};
    }

    // explosions.gif: a small blast (row 0) and a big one growing (row 1) then fading (row 2).
    rengine::AnimationSet explosionAnimations()
    {
        std::vector<sf::IntRect> frames;
        for (int x : {130, 162, 194, 228, 261, 294})
            frames.emplace_back(sf::Vector2i{x, 1}, sf::Vector2i{32, 32});
        return {{"blast", rengine::AnimationClip(frames, 60, false)}};
    }

    rengine::AnimationSet bigExplosionAnimations()
    {
        std::vector<sf::IntRect> frames;
        for (int x : {130, 196, 260})
            frames.emplace_back(sf::Vector2i{x, 34}, sf::Vector2i{64, 64});
        for (int i = 0; i < 6; ++i)
            frames.emplace_back(sf::Vector2i{1 + 65 * i, 99}, sf::Vector2i{64, 64});
        return {{"blast", rengine::AnimationClip(frames, 55, false)}};
    }
}

rtype::GameClient::GameClient(rengine::Engine &engine) :
    _engine(engine),
    _playerTexture(engine.getModule<rengine::ResourceManager>().loadTexture("player.gif")),
    _enemyTexture(engine.getModule<rengine::ResourceManager>().loadTexture("enemy.gif")),
    _missileTexture(engine.getModule<rengine::ResourceManager>().loadTexture("missile.png")),
    _bossTexture(engine.getModule<rengine::ResourceManager>().loadTexture("boss.gif")),
    _explosionTexture(engine.getModule<rengine::ResourceManager>().loadTexture("explosions.gif")),
    _effectsTexture(engine.getModule<rengine::ResourceManager>().loadTexture("effects.gif")),
    _shootSound(engine.getModule<rengine::ResourceManager>().loadSound("CMN.BD_00013.wav")),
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
    _bossAnimations(std::make_shared<const rengine::AnimationSet>(bossAnimations())),
    _orbAnimations(std::make_shared<const rengine::AnimationSet>(orbAnimations())),
    _spinnerAnimations(std::make_shared<const rengine::AnimationSet>(spinnerAnimations())),
    _explosionAnimations(std::make_shared<const rengine::AnimationSet>(explosionAnimations())),
    _bigExplosionAnimations(std::make_shared<const rengine::AnimationSet>(bigExplosionAnimations()))
{
    _engine.getEventBus().subscribe<rengine::OnKeyPressed>([this](rengine::OnKeyPressed const &e) {
        if (e.event.code == sf::Keyboard::Key::Enter)
            toggleReady();
        else if (e.event.code == sf::Keyboard::Key::Escape)
            _engine.quit();
    });
    requestScene(LOBBY_SCENE);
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
    requestScene(LOBBY_SCENE);
}

void rtype::GameClient::resetWorld()
{
    if (_localShip)
        killEntity(*_localShip);
    for (auto const &[netId, remote] : _remotes)
        if (remote.entity)
            killEntity(*remote.entity);
    if (_bossBar)
        killEntity(*_bossBar);
    _bossBar.reset();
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
    auto &network = _engine.getModule<rengine::NetworkManager>();
    for (auto const &room : list.rooms) {
        if (room.phase == net::RoomPhase::Waiting && room.players < room.maxPlayers) {
            network.send(net::encode(net::RoomJoinPacket{room.roomId}));
            return;
        }
    }
    if (list.rooms.empty()) {
        network.send(
            net::encode(net::RoomCreatePacket{static_cast<std::uint8_t>(net::MAX_PLAYERS)}));
        return;
    }
    _banner = "the room is full or in game, waiting...";
}

void rtype::GameClient::onRoomState(net::RoomStatePacket const &state)
{
    auto const me =
        std::find_if(state.members.begin(), state.members.end(),
                     [this](net::RoomMember const &m) { return m.clientId == _clientId; });
    if (me == state.members.end())
        return;
    bool const wasPlaying = _room && _room->phase == net::RoomPhase::InGame;

    _room = state;
    _banner.clear();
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
    switch (error.code) {
    case net::RoomErrorCode::RoomFull:
        _banner = "room full";
        break;
    case net::RoomErrorCode::GameInProgress:
        _banner = "game in progress, waiting...";
        break;
    case net::RoomErrorCode::TooManyRooms:
        _banner = "a room already exists, joining it...";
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
    if (!isConnected() || now < _nextLobbyRequest)
        return;
    _nextLobbyRequest = now + LOBBY_RETRY;
    auto &network = _engine.getModule<rengine::NetworkManager>();
    if (!_room)
        network.send(net::encode(net::PacketType::RoomListRequest));
    else if (_room->phase == net::RoomPhase::Waiting)
        network.send(net::encode(net::ReadyPacket{_wantReady}));
}

void rtype::GameClient::updateTitle()
{
    std::ostringstream title;

    title << "R-Type";
    if (!isConnected()) {
        title << " | connecting...";
    } else if (!_room) {
        title << " | looking for a room";
    } else if (_room->phase == net::RoomPhase::Waiting) {
        std::size_t ready = 0;
        for (auto const &m : _room->members)
            ready += m.ready;
        title << " | room " << _room->roomId << ": " << _room->members.size() << "/"
              << int(_room->maxPlayers) << " players, " << ready
              << " ready | Enter: " << (_wantReady ? "not ready" : "ready");
    } else {
        title << " | in game" << (_localShip ? "" : " (destroyed)");
    }
    if (!_banner.empty())
        title << " | " << _banner;
    if (title.str() != _title) {
        _title = title.str();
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
        it->second.samples.push_back({time, position, state.state, state.health});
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
    std::optional<std::uint8_t> bossHealth;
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
            Sample const &a = samples[0];
            Sample const &b = samples[1];
            position = a.position + (b.position - a.position) *
                                        static_cast<float>((now - a.time) / (b.time - a.time));
        }
        if (remote.entity)
            moveEntity(*remote.entity, position);
        else
            remote.entity = spawn(it->first, remote.type, position);
        applyState(*remote.entity, samples.front());
        if (remote.type == net::EntityType::Boss)
            bossHealth = std::max(bossHealth.value_or(0), samples.front().health);
        ++it;
    }
    updateBossBar(bossHealth);
}

void rtype::GameClient::applyState(std::size_t entity, Sample const &sample)
{
    auto &r = _engine.getRegistry();
    auto &bosses = r.getComponents<BossVisual>();
    auto &flashes = r.getComponents<HitFlash>();

    if (entity < bosses.size() && bosses[entity])
        bosses[entity]->state = sample.state;
    if (entity < flashes.size() && flashes[entity])
        flashes[entity]->onHealth(sample.health);
}

void rtype::GameClient::updateBossBar(std::optional<std::uint8_t> health)
{
    auto &r = _engine.getRegistry();

    if (!health || *health == 0) {
        if (_bossBar)
            killEntity(*_bossBar);
        _bossBar.reset();
        return;
    }
    if (!_bossBar) {
        rengine::entity_t bar = r.spawnEntity();
        r.addComponent(bar,
                       rengine::Sprite(_effectsTexture, BAR_RECT.position.x, BAR_RECT.position.y,
                                       BAR_RECT.size.x, BAR_RECT.size.y, HUD_Z));
        r.addComponent(bar, rengine::Transform((area().x - BAR_WIDTH) / 2, BAR_Y));
        _bossBar = bar;
    }
    auto &transforms = r.getComponents<rengine::Transform>();
    if (*_bossBar < transforms.size() && transforms[*_bossBar])
        transforms[*_bossBar]->scale = {BAR_WIDTH * *health / 100.f / BAR_RECT.size.x, 2.f};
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
        r.addComponent(e, HitFlash{});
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
        r.addComponent(e, rengine::Sprite(_bossTexture, 1));
        r.addComponent(e, rengine::Animation(_bossAnimations, "idle"));
        r.addComponent(e, BossVisual{});
        break;
    case net::EntityType::BossFireball:
        r.addComponent(e, rengine::Sprite(_bossTexture, 544, 2000, 16, 15, 2));
        break;
    case net::EntityType::BossOrb:
        r.addComponent(e, rengine::Sprite(_bossTexture, 2));
        r.addComponent(e, rengine::Animation(_orbAnimations, "spin"));
        break;
    case net::EntityType::BossSpinner:
        r.addComponent(e, rengine::Sprite(_bossTexture, 2));
        r.addComponent(e, rengine::Animation(_spinnerAnimations, "spin"));
        break;
    case net::EntityType::Explosion:
    case net::EntityType::BigExplosion: {
        bool const big = type == net::EntityType::BigExplosion;
        r.addComponent(e, rengine::Sprite(_explosionTexture, 5));
        r.addComponent(
            e, rengine::Animation(big ? _bigExplosionAnimations : _explosionAnimations, "blast"));
        _engine.getModule<rengine::SoundManager>().play(
            {.sound = _shootSound, .volume = big ? 45.f : 30.f, .pitch = big ? 0.45f : 0.7f});
        break;
    }
    default:
        r.addComponent(e, rengine::Sprite(rengine::ResourceManager::DEFAULT_TEXTURE));
        break;
    }
    return e;
}
