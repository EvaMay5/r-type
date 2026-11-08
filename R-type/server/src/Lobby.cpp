/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Lobby
*/

#include <algorithm>
#include <iostream>
#include "Lobby.hpp"
#include "SceneChanged.hpp"

rtype::Lobby::Lobby(GameServer &server) :
    _server(server)
{
    _server.getEngine().getEventBus().subscribe<rengine::SceneChanged>(
        [this](rengine::SceneChanged const &) {
            for (auto const &room : _rooms)
                sendState(room);
        });
}

rengine::SceneManager &rtype::Lobby::scenes()
{
    return _server.getEngine().getModule<rengine::SceneManager>();
}

void rtype::Lobby::sendRoomList(GameServer::Client const &client)
{
    net::RoomListPacket list;

    for (auto const &room : _rooms) {
        list.rooms.push_back({
            .roomId = room.id,
            .players = static_cast<std::uint8_t>(room.members.size()),
            .maxPlayers = room.maxPlayers,
            .phase = room.phase,
        });
    }
    _server.sendTo(client.endpoint, net::encode(list));
}

void rtype::Lobby::createRoom(GameServer::Client &client, net::RoomCreatePacket const &request)
{
    if (auto current = roomOf(client.id))
        return sendState(current->get());
    if (request.maxPlayers < 1 || request.maxPlayers > net::MAX_PLAYERS)
        return sendError(client, net::RoomErrorCode::InvalidParams);
    if (_rooms.size() >= MAX_HOSTED_ROOMS)
        return sendError(client, net::RoomErrorCode::TooManyRooms);

    Room &room = _rooms.emplace_back(Room{.id = _nextRoomId++,
                                          .maxPlayers = request.maxPlayers,
                                          .ownerClientId = client.id,
                                          .members = {}});
    if (_nextRoomId == 0)
        _nextRoomId = 1;
    std::cout << "[Lobby] client " << client.id << " created room " << room.id << std::endl;
    addMember(room, client);
}

void rtype::Lobby::joinRoom(GameServer::Client &client, net::RoomJoinPacket const &request)
{
    auto current = roomOf(client.id);

    if (current && current->get().id == request.roomId)
        return sendState(current->get());
    auto room = findRoom(request.roomId);
    if (!room)
        return sendError(client, net::RoomErrorCode::RoomNotFound);
    if (room->get().phase != net::RoomPhase::Waiting)
        return sendError(client, net::RoomErrorCode::GameInProgress);
    if (room->get().members.size() >= room->get().maxPlayers)
        return sendError(client, net::RoomErrorCode::RoomFull);
    if (current)
        leaveRoom(client);
    if (auto target = findRoom(request.roomId))
        addMember(target->get(), client);
}

void rtype::Lobby::leaveRoom(GameServer::Client &client)
{
    if (auto room = roomOf(client.id))
        removeMember(room->get(), client.id);
}

void rtype::Lobby::setReady(GameServer::Client &client, bool ready)
{
    auto found = roomOf(client.id);
    if (!found || found->get().phase != net::RoomPhase::Waiting)
        return;
    Room &room = found->get();
    auto member = std::find_if(room.members.begin(), room.members.end(),
                               [&client](Member const &m) { return m.clientId == client.id; });
    if (member->ready == ready)
        return;
    member->ready = ready;
    if (allReady(room))
        startGame(room);
    else
        sendState(room);
}

void rtype::Lobby::update()
{
    for (auto &room : _rooms) {
        std::vector<std::uint32_t> gone;
        for (auto const &m : room.members)
            if (!_server.findClient(m.clientId))
                gone.push_back(m.clientId);
        for (auto id : gone)
            removeMember(room, id);
    }
    std::erase_if(_rooms, [](Room const &room) {
        if (room.members.empty())
            std::cout << "[Lobby] room " << room.id << " deleted (empty)" << std::endl;
        return room.members.empty();
    });

    auto const now = GameServer::Clock::now();
    if (now < _nextBroadcast)
        return;
    _nextBroadcast = now + STATE_INTERVAL;
    for (auto const &room : _rooms)
        sendState(room);
}

rtype::Lobby::RoomRef rtype::Lobby::findRoom(std::uint16_t id)
{
    auto it =
        std::find_if(_rooms.begin(), _rooms.end(), [id](Room const &r) { return r.id == id; });
    if (it == _rooms.end())
        return std::nullopt;
    return std::ref(*it);
}

rtype::Lobby::RoomRef rtype::Lobby::roomOf(std::uint32_t clientId)
{
    auto it = std::find_if(_rooms.begin(), _rooms.end(), [clientId](Room const &r) {
        return std::any_of(r.members.begin(), r.members.end(),
                           [clientId](Member const &m) { return m.clientId == clientId; });
    });
    if (it == _rooms.end())
        return std::nullopt;
    return std::ref(*it);
}

void rtype::Lobby::addMember(Room &room, GameServer::Client &client)
{
    auto const slot = freeSlot(room);

    if (!slot)
        return sendError(client, net::RoomErrorCode::RoomFull);
    room.members.push_back(Member{.clientId = client.id, .slot = *slot});
    std::cout << "[Lobby] client " << client.id << " joined room " << room.id << " (slot "
              << int(*slot) << ")" << std::endl;
    sendState(room);
}

void rtype::Lobby::removeMember(Room &room, std::uint32_t clientId)
{
    auto it = std::find_if(room.members.begin(), room.members.end(),
                           [clientId](Member const &m) { return m.clientId == clientId; });

    if (it == room.members.end())
        return;
    room.members.erase(it);
    if (auto found = _server.findClient(clientId)) {
        GameServer::Client &client = found->get();
        if (client.ship)
            _server.destroy(*client.ship);
        client.inGame = false;
        client.shipNetId = 0;
    }
    std::cout << "[Lobby] client " << clientId << " left room " << room.id << std::endl;
    if (room.members.empty()) {
        if (room.phase == net::RoomPhase::InGame) {
            _server.stopPlaying();
            scenes().changeScene(LOBBY_SCENE);
        }
        return;
    }
    if (room.ownerClientId == clientId) {
        room.ownerClientId = std::min_element(room.members.begin(), room.members.end(),
                                              [](Member const &a, Member const &b) {
                                                  return a.clientId < b.clientId;
                                              })
                                 ->clientId;
    }
    if (room.phase == net::RoomPhase::Waiting && allReady(room))
        startGame(room);
    else
        sendState(room);
}

void rtype::Lobby::startGame(Room &room)
{
    for (auto const &m : room.members)
        if (auto client = _server.findClient(m.clientId))
            _server.startPlaying(client->get(), m.slot);
    room.phase = net::RoomPhase::InGame;
    std::cout << "[Lobby] room " << room.id << ": game started" << std::endl;
    scenes().emit(START_OUTCOME);
    sendState(room);
}

void rtype::Lobby::endAllGames()
{
    for (auto &room : _rooms)
        if (room.phase == net::RoomPhase::InGame)
            endGame(room);
}

void rtype::Lobby::endGame(Room &room)
{
    _server.stopPlaying();
    room.phase = net::RoomPhase::Waiting;
    for (auto &m : room.members)
        m.ready = false;
    std::cout << "[Lobby] room " << room.id << ": game over" << std::endl;
    sendState(room);
}

void rtype::Lobby::sendState(Room const &room)
{
    net::RoomStatePacket state{.roomId = room.id,
                               .ownerClientId = room.ownerClientId,
                               .maxPlayers = room.maxPlayers,
                               .phase = room.phase,
                               .members = {},
                               .scene = scenes().current().value_or("")};

    for (auto const &m : room.members) {
        auto const client = _server.findClient(m.clientId);
        state.members.push_back({.clientId = m.clientId,
                                 .slot = m.slot,
                                 .ready = m.ready,
                                 .shipNetId = client ? client->get().shipNetId : 0});
    }
    auto const data = net::encode(state);
    for (auto const &m : room.members)
        if (auto const client = _server.findClient(m.clientId))
            _server.sendTo(client->get().endpoint, data);
}

void rtype::Lobby::sendError(GameServer::Client const &client, net::RoomErrorCode code)
{
    _server.sendTo(client.endpoint, net::encode(net::RoomErrorPacket{code}));
}

std::optional<std::uint8_t> rtype::Lobby::freeSlot(Room const &room)
{
    for (std::uint8_t slot = 0; slot < net::MAX_PLAYERS; ++slot) {
        bool const taken = std::any_of(room.members.begin(), room.members.end(),
                                       [slot](Member const &m) { return m.slot == slot; });
        if (!taken)
            return slot;
    }
    return std::nullopt;
}

bool rtype::Lobby::allReady(Room const &room)
{
    return !room.members.empty() && std::all_of(room.members.begin(), room.members.end(),
                                                [](Member const &m) { return m.ready; });
}
