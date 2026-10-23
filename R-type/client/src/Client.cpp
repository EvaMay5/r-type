/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Client
*/

#include <iostream>
#include <sstream>
#include "Client.hpp"
#include "Codec.hpp"
#include "EngineStopping.hpp"
#include "NetworkManager.hpp"
#include "ResourceManager.hpp"
#include "GraphicsManager.hpp"
#include "InputManager.hpp"
#include "SoundManager.hpp"
#include "OnKeyPressed.hpp"
#include "NetEntity.hpp"
#include "PlayerShip.hpp"
#include "ShipAnimationSystem.hpp"
#include "ExtrapolationSystem.hpp"
#include "BlinkSystem.hpp"

using Key = sf::Keyboard::Key;
using rtnp::SessionState;

namespace
{
    // The client uses every module; returns the network one for ServerConnection.
    rengine::NetworkManager &addModules(rengine::Engine &engine)
    {
        auto &network = engine.addModule<rengine::NetworkManager>();
        engine.addModule<rengine::ResourceManager>("assets");
        engine.addModule<rengine::GraphicsManager>(rengine::WindowConfig{.title = "R-Type", .width = 1280, .height = 720});
        engine.addModule<rengine::InputManager>();
        engine.addModule<rengine::SoundManager>();
        return network;
    }
}

rtype::Client::Client(ClientOptions options) :
    _options(std::move(options)),
    _engine({.tickRate = rtnp::TICK_RATE, .worldSize = {rtnp::PLAYFIELD_WIDTH, rtnp::PLAYFIELD_HEIGHT}}),
    _server(addModules(_engine)),
    _world(_engine)
{
    auto &r = _engine.getRegistry();
    auto &bus = _engine.getEventBus();

    r.registerComponent<NetEntity>();
    r.registerComponent<PlayerShip>();
    _engine.registerSystem(std::make_unique<ExtrapolationSystem>());
    _engine.registerSystem(std::make_unique<ShipAnimationSystem>());
    _engine.registerSystem(std::make_unique<BlinkSystem>());

    bus.subscribe<rengine::OnKeyPressed>([this](rengine::OnKeyPressed const &e) { onKeyPressed(e.event.code); });
    // Say goodbye while the socket is still open.
    bus.subscribe<rengine::EngineStopping>([this](rengine::EngineStopping const &) { _server.disconnect(); });
}

int rtype::Client::run()
{
    if (!rtnp::isValidString(_options.name, rtnp::MAX_PLAYER_NAME)) {
        std::cerr << "Invalid name: 1 to " << rtnp::MAX_PLAYER_NAME << " printable ASCII characters" << std::endl;
        return 84;
    }
    if (!_server.connect(_options.host, _options.port, _options.name))
        return 84;
    _world.factory().createBackground();
    _banner = "connecting to " + _options.host + ":" + _options.port + "...";
    _engine.run([this](rengine::Engine &) { tick(); });
    return 0;
}

void rtype::Client::tick()
{
    auto const now = ServerConnection::Clock::now();
    auto const before = _server.state();

    _server.update(now);
    if (_server.status() == ServerConnection::Status::Closed) {
        std::string const banner = "disconnected: " + _server.closeReason();
        if (_banner != banner) {
            _world.clear();
            _engine.getModule<rengine::SoundManager>().stopMusic();
            _banner = banner;
        }
        updateTitle();
        return;
    }
    if (before == SessionState::Handshake && _server.state() == SessionState::Lobby)
        requestRoomList(std::chrono::milliseconds(0));
    while (auto message = _server.poll())
        handle(*message);
    if (_nextRoomListRequest && now >= *_nextRoomListRequest && _server.state() == SessionState::Lobby) {
        _nextRoomListRequest.reset();
        _server.send(rtnp::RoomListRequest{});
    }
    if (_server.state() == SessionState::InGame && _receivedSnapshot)
        sendInput();
    updateTitle();
}

void rtype::Client::handle(rtnp::Message const &message)
{
    if (auto const *list = std::get_if<rtnp::RoomList>(&message)) {
        onRoomList(*list);
    } else if (auto const *state = std::get_if<rtnp::RoomState>(&message)) {
        onRoomState(*state);
    } else if (auto const *start = std::get_if<rtnp::GameStart>(&message)) {
        onGameStart(*start);
    } else if (auto const *snapshot = std::get_if<rtnp::WorldSnapshot>(&message)) {
        _world.apply(*snapshot);
        _receivedSnapshot = true;
    } else if (auto const *destroy = std::get_if<rtnp::EntityDestroy>(&message)) {
        _world.destroy(*destroy);
    } else if (auto const *status = std::get_if<rtnp::PlayerStatus>(&message)) {
        _statuses[status->slot] = *status;
    } else if (auto const *event = std::get_if<rtnp::GameEvent>(&message)) {
        if (event->event == rtnp::GameEventType::WaveStart)
            _wave = event->param;
        else if (event->event == rtnp::GameEventType::PlayerLeft && event->param < _statuses.size())
            _statuses[event->param].reset();
        // Unknown event codes are ignored.
    } else if (auto const *over = std::get_if<rtnp::GameOver>(&message)) {
        onGameOver(*over);
    } else if (auto const *error = std::get_if<rtnp::Error>(&message)) {
        onError(*error);
    }
}

void rtype::Client::onRoomList(rtnp::RoomList const &list)
{
    for (auto const &room : list.rooms) {
        if (room.state == rtnp::RoomStatus::Waiting && room.players < room.maxPlayers) {
            _server.send(rtnp::RoomJoin{.roomId = room.roomId});
            return;
        }
    }
    if (list.rooms.empty()) {
        _server.send(rtnp::RoomCreate{.name = "R-Type", .maxPlayers = rtnp::MAX_ROOM_PLAYERS});
        return;
    }
    _banner = "the room is full or in game, waiting...";
    requestRoomList(ROOM_LIST_RETRY);
}

void rtype::Client::onRoomState(rtnp::RoomState const &state)
{
    _server.setState(SessionState::Room);
    _room = state;
    _banner.clear();
}

void rtype::Client::onGameStart(rtnp::GameStart const &start)
{
    _server.setState(SessionState::Loading);
    _slot = start.yourSlot;
    _world.clear();
    _world.setLocalSlot(_slot);
    _statuses = {};
    _wave = 0;
    _receivedSnapshot = false;
    _nextInputSeq = 1;
    _inputHistory.clear();
    // Assets are loaded once by the ResourceManager: nothing else to load.
    _server.send(rtnp::GameLoaded{});
    // The server starts sending snapshots once every player is loaded.
    _server.setState(SessionState::InGame);
    _engine.getModule<rengine::SoundManager>().playMusic("music.wav");
}

void rtype::Client::onGameOver(rtnp::GameOver const &over)
{
    std::ostringstream text;

    text << (over.result == rtnp::GameResult::Victory ? "VICTORY" : over.result == rtnp::GameResult::Defeat ? "DEFEAT" : "ABORTED");
    for (auto const &score : over.scores)
        text << "  P" << int(score.slot) + 1 << ": " << score.score;
    _banner = text.str();
    std::cout << "[Client] game over: " << _banner << std::endl;
    _server.setState(SessionState::Room);
    _world.clear();
    _engine.getModule<rengine::SoundManager>().stopMusic();
}

void rtype::Client::onError(rtnp::Error const &error)
{
    std::cout << "[Client] server error: " << rtnp::reasonToString(error.code) << std::endl;
    if (_server.state() == SessionState::Lobby) {
        // ROOM_JOIN / ROOM_CREATE failed (someone was faster): look again.
        _banner = rtnp::reasonToString(error.code);
        requestRoomList(std::chrono::seconds(1));
    } else if (error.code == rtnp::Reason::Timeout
        && error.relatedOpcode == static_cast<std::uint8_t>(rtnp::Opcode::GameLoaded)) {
        // Too slow to load: the server removed us from the room.
        _banner = "removed from the room (loading timeout)";
        backToLobby();
    }
}

void rtype::Client::onKeyPressed(Key key)
{
    if (key == Key::Escape) {
        _engine.quit();
    } else if (key == Key::Enter && _server.state() == SessionState::Room) {
        _server.send(rtnp::PlayerReady{.ready = !isReady()});
    }
}

void rtype::Client::requestRoomList(std::chrono::milliseconds delay)
{
    _nextRoomListRequest = ServerConnection::Clock::now() + delay;
}

void rtype::Client::backToLobby()
{
    _server.setState(SessionState::Lobby);
    _room.reset();
    _world.clear();
    _engine.getModule<rengine::SoundManager>().stopMusic();
    requestRoomList(ROOM_LIST_RETRY);
}

void rtype::Client::sendInput()
{
    auto const &input = _engine.getModule<rengine::InputManager>();
    std::uint8_t buttons = 0;

    if (input.isKeyDown(Key::Up))
        buttons |= rtnp::Buttons::UP;
    if (input.isKeyDown(Key::Down))
        buttons |= rtnp::Buttons::DOWN;
    if (input.isKeyDown(Key::Left))
        buttons |= rtnp::Buttons::LEFT;
    if (input.isKeyDown(Key::Right))
        buttons |= rtnp::Buttons::RIGHT;
    if (input.isKeyDown(Key::Space))
        buttons |= rtnp::Buttons::FIRE;
    if (input.isKeyDown(Key::LShift))
        buttons |= rtnp::Buttons::FORCE;

    // Every packet repeats the last 8 inputs, newest first: up to 7 lost
    // packets in a row cost nothing.
    _inputHistory.push_front({_nextInputSeq++, buttons});
    if (_inputHistory.size() > rtnp::INPUT_HISTORY)
        _inputHistory.pop_back();
    _server.send(rtnp::PlayerInput{.inputs = {_inputHistory.begin(), _inputHistory.end()}});
    _world.prediction().predict(_inputHistory.front());
}

void rtype::Client::updateTitle()
{
    std::ostringstream title;

    title << "R-Type - " << _options.name;
    switch (_server.state()) {
        case SessionState::Handshake:
        case SessionState::Lobby:
            break;
        case SessionState::Room:
            if (_room) {
                std::size_t ready = 0;
                for (auto const &m : _room->members)
                    ready += m.ready;
                title << " | room " << _room->roomId << ": " << _room->members.size() << "/" << int(_room->maxPlayers)
                      << " players, " << ready << " ready | Enter: " << (isReady() ? "not ready" : "ready");
            }
            break;
        case SessionState::Loading:
        case SessionState::InGame:
            title << " | wave " << _wave << "/10";
            if (auto const &me = _statuses[_slot])
                title << " | lives " << int(me->lives) << " | score " << me->score;
            for (std::size_t slot = 0; slot < _statuses.size(); ++slot) {
                if (slot != _slot && _statuses[slot])
                    title << " | P" << slot + 1 << " " << _statuses[slot]->score;
            }
            break;
    }
    if (!_banner.empty())
        title << " | " << _banner;
    if (title.str() != _title) {
        _title = title.str();
        _engine.getModule<rengine::GraphicsManager>().setTitle(_title);
    }
}

bool rtype::Client::isReady() const
{
    if (!_room)
        return false;
    for (auto const &m : _room->members) {
        if (m.clientId == _server.clientId())
            return m.ready;
    }
    return false;
}
