/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Lobby
*/

#include <algorithm>
#include <iostream>
#include <exception>
#include "Lobby.hpp"

rtype::Lobby::Lobby(GameServer &server) :
    _server(server)
{}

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

    std::uint16_t const id = allocateRoomId();
    std::unique_ptr<World> world;
    try {
        world = std::make_unique<World>(_server, *this, id);
    } catch (std::exception const &e) {
        std::cerr << "[Lobby] cannot create room " << id << ": " << e.what() << std::endl;
        return sendError(client, net::RoomErrorCode::TooManyRooms);
    }
    Room &room = _rooms.emplace_back(Room{.id = id,
                                          .maxPlayers = request.maxPlayers,
                                          .ownerClientId = client.id,
                                          .members = {},
                                          .world = std::move(world)});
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

void rtype::Lobby::selectLevel(GameServer::Client &client, std::uint8_t level)
{
    auto found = roomOf(client.id);

    if (!found || level < 1 || level > net::LEVEL_COUNT)
        return;
    Room &room = found->get();
    if (room.ownerClientId != client.id || room.phase != net::RoomPhase::Waiting ||
        room.level == level)
        return;
    room.level = level;
    std::cout << "[Lobby] room " << room.id << ": level " << int(level) << " selected" << std::endl;
    sendState(room);
}

void rtype::Lobby::pushInput(GameServer::Client const &client, net::InputPacket const &input)
{
    if (auto room = roomOf(client.id); room && room->get().phase == net::RoomPhase::InGame)
        room->get().world->pushInput(client.id, input);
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
    for (std::size_t i = 0; i < _rooms.size(); ++i)
        _rooms[i].world->step();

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

std::uint16_t rtype::Lobby::allocateRoomId()
{
    while (_nextRoomId == 0 || findRoom(_nextRoomId))
        ++_nextRoomId;
    return _nextRoomId++;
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
    room.world->removePlayer(clientId);
    std::cout << "[Lobby] client " << clientId << " left room " << room.id << std::endl;
    if (room.members.empty())
        return;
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
    std::vector<std::pair<std::uint32_t, std::uint8_t>> players;

    for (auto const &m : room.members) {
        players.emplace_back(m.clientId, m.slot);
        if (auto client = _server.findClient(m.clientId))
            client->get().lastSequence.reset();
    }
    room.world->start(players, room.level);
    room.phase = net::RoomPhase::InGame;
    std::cout << "[Lobby] room " << room.id << ": game started at level " << int(room.level)
              << std::endl;
    sendState(room);
}

void rtype::Lobby::onSceneChanged(std::uint16_t roomId)
{
    if (auto room = findRoom(roomId))
        sendState(room->get());
}

void rtype::Lobby::endGame(std::uint16_t roomId)
{
    auto found = findRoom(roomId);

    if (!found || found->get().phase != net::RoomPhase::InGame)
        return;
    Room &room = found->get();
    room.world->stop();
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
                               .level = room.level,
                               .members = {},
                               .scene = room.world->scene()};

    for (auto const &m : room.members) {
        state.members.push_back({.clientId = m.clientId,
                                 .slot = m.slot,
                                 .ready = m.ready,
                                 .shipNetId = room.world->shipNetId(m.clientId)});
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
