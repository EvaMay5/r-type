/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Lobby
*/

#include <algorithm>
#include <iostream>
#include <random>
#include "Lobby.hpp"

rtype::Lobby::Lobby(SessionTable &sessions, Game &game) : _sessions(sessions), _game(game)
{
    _game.setSender([this](std::uint8_t slot, rtnp::Message const &message) { sendToSlot(slot, message); });
}

bool rtype::Lobby::handle(Session &session, rtnp::Message const &message)
{
    if (std::holds_alternative<rtnp::RoomListRequest>(message)) {
        sendRoomList(session);
    } else if (auto const *create = std::get_if<rtnp::RoomCreate>(&message)) {
        createRoom(session, *create);
    } else if (auto const *join = std::get_if<rtnp::RoomJoin>(&message)) {
        joinRoom(session, *join);
    } else if (std::holds_alternative<rtnp::RoomLeave>(message)) {
        leave(session);
    } else if (auto const *ready = std::get_if<rtnp::PlayerReady>(&message)) {
        setReady(session, ready->ready);
    } else if (std::holds_alternative<rtnp::GameLoaded>(message)) {
        gameLoaded(session);
    } else if (auto const *input = std::get_if<rtnp::PlayerInput>(&message)) {
        Room *room = findRoom(session.roomId);
        Member *member = room ? findMember(*room, session.clientId) : nullptr;
        if (member && room->phase == Phase::InGame)
            return _game.pushInput(member->slot, *input);
    }
    return true;
}

void rtype::Lobby::leave(Session &session)
{
    leaveRoom(session);
    deleteEmptyRooms();
}

void rtype::Lobby::leaveRoom(Session &session)
{
    Room *room = findRoom(session.roomId);

    if (room)
        removeMember(*room, session.clientId);
    session.roomId = 0;
    session.state = rtnp::SessionState::Lobby;
}

void rtype::Lobby::update(Clock::time_point now)
{
    for (auto &room : _rooms) {
        if (room.phase == Phase::Loading && now - room.loadingSince >= LOADING_TIMEOUT) {
            // Late players are removed from the room (section 6).
            std::vector<std::uint16_t> late;
            for (auto const &m : room.members) {
                if (!m.loaded)
                    late.push_back(m.clientId);
            }
            for (std::uint16_t id : late) {
                if (Session *s = _sessions.findById(id)) {
                    s->send(rtnp::Error{.code = rtnp::Reason::Timeout,
                        .relatedOpcode = static_cast<std::uint8_t>(rtnp::Opcode::GameLoaded)});
                    leaveRoom(*s); // empty rooms are deleted after the loop
                }
            }
            if (!room.members.empty() && room.phase == Phase::Loading)
                startGame(room);
        }
        if (room.phase == Phase::InGame) {
            if (auto result = _game.takeResult())
                endGame(room, *result);
        }
    }
    deleteEmptyRooms();
}

void rtype::Lobby::sendRoomList(Session &session)
{
    rtnp::RoomList list;

    for (auto const &room : _rooms) {
        list.rooms.push_back({
            .roomId = room.id,
            .name = room.name,
            .players = static_cast<std::uint8_t>(room.members.size()),
            .maxPlayers = room.maxPlayers,
            .state = room.phase == Phase::Waiting ? rtnp::RoomStatus::Waiting : rtnp::RoomStatus::InGame});
    }
    session.send(list);
}

void rtype::Lobby::createRoom(Session &session, rtnp::RoomCreate const &request)
{
    auto const error = [&session](rtnp::Reason code) {
        session.send(rtnp::Error{.code = code, .relatedOpcode = static_cast<std::uint8_t>(rtnp::Opcode::RoomCreate)});
    };

    if (request.maxPlayers < 1 || request.maxPlayers > rtnp::MAX_ROOM_PLAYERS)
        return error(rtnp::Reason::InvalidRoomParams);
    if (_rooms.size() >= std::min(MAX_HOSTED_ROOMS, rtnp::MAX_ROOMS))
        return error(rtnp::Reason::TooManyRooms);

    Room &room = _rooms.emplace_back(Room{
        .id = _nextRoomId++, .name = request.name, .maxPlayers = request.maxPlayers, .ownerClientId = session.clientId});
    if (_nextRoomId == 0)
        _nextRoomId = 1;
    std::cout << "[Lobby] " << session.name << " created room " << room.id << " \"" << room.name << "\"" << std::endl;
    addMember(room, session);
}

void rtype::Lobby::joinRoom(Session &session, rtnp::RoomJoin const &request)
{
    auto const error = [&session](rtnp::Reason code) {
        session.send(rtnp::Error{.code = code, .relatedOpcode = static_cast<std::uint8_t>(rtnp::Opcode::RoomJoin)});
    };
    Room *room = findRoom(request.roomId);

    if (!room)
        return error(rtnp::Reason::RoomNotFound);
    if (room->phase != Phase::Waiting)
        return error(rtnp::Reason::GameInProgress);
    if (room->members.size() >= room->maxPlayers)
        return error(rtnp::Reason::RoomFull);
    addMember(*room, session);
}

void rtype::Lobby::setReady(Session &session, bool ready)
{
    Room *room = findRoom(session.roomId);
    Member *member = room ? findMember(*room, session.clientId) : nullptr;

    if (!member || room->phase != Phase::Waiting)
        return;
    member->ready = ready;
    broadcastState(*room);
    if (allReady(*room))
        startLoading(*room);
}

void rtype::Lobby::gameLoaded(Session &session)
{
    Room *room = findRoom(session.roomId);
    Member *member = room ? findMember(*room, session.clientId) : nullptr;

    if (!member || room->phase != Phase::Loading)
        return;
    member->loaded = true;
    if (allLoaded(*room))
        startGame(*room);
}

void rtype::Lobby::addMember(Room &room, Session &session)
{
    auto const slot = freeSlot(room);

    if (!slot)
        return;
    room.members.push_back(Member{.clientId = session.clientId, .slot = *slot});
    session.roomId = room.id;
    session.state = rtnp::SessionState::Room;
    std::cout << "[Lobby] " << session.name << " joined room " << room.id << " (slot " << int(*slot) << ")" << std::endl;
    broadcastState(room);
}

void rtype::Lobby::removeMember(Room &room, std::uint16_t clientId)
{
    auto it = std::find_if(room.members.begin(), room.members.end(),
        [clientId](Member const &m) { return m.clientId == clientId; });

    if (it == room.members.end())
        return;
    std::uint8_t const slot = it->slot;
    room.members.erase(it);
    if (room.phase != Phase::Waiting)
        _game.removePlayer(slot);
    if (room.members.empty())
        return;
    // The lowest remaining client_id becomes owner.
    if (room.ownerClientId == clientId) {
        room.ownerClientId = std::min_element(room.members.begin(), room.members.end(),
            [](Member const &a, Member const &b) { return a.clientId < b.clientId; })->clientId;
    }
    if (room.phase == Phase::Waiting) {
        broadcastState(room);
        if (allReady(room))
            startLoading(room);
    } else if (room.phase == Phase::Loading && allLoaded(room)) {
        startGame(room);
    }
}

void rtype::Lobby::startLoading(Room &room)
{
    std::vector<std::uint8_t> slots;

    for (auto const &m : room.members)
        slots.push_back(m.slot);
    room.phase = Phase::Loading;
    room.loadingSince = Clock::now();

    rtnp::GameStart start{.levelId = 1, .rngSeed = std::random_device{}(), .players = _game.prepare(slots)};
    for (auto &m : room.members) {
        m.loaded = false;
        Session *s = _sessions.findById(m.clientId);
        if (!s)
            continue;
        start.yourSlot = m.slot;
        s->send(start);
        s->state = rtnp::SessionState::Loading;
    }
    std::cout << "[Lobby] room " << room.id << ": GAME_START, waiting for players to load" << std::endl;
}

void rtype::Lobby::startGame(Room &room)
{
    room.phase = Phase::InGame;
    for (auto const &m : room.members) {
        if (Session *s = _sessions.findById(m.clientId))
            s->state = rtnp::SessionState::InGame;
    }
    _game.begin();
    std::cout << "[Lobby] room " << room.id << ": game started" << std::endl;
}

void rtype::Lobby::endGame(Room &room, rtnp::GameOver const &result)
{
    sendToRoom(room, result);
    _game.stop();
    room.phase = Phase::Waiting;
    for (auto &m : room.members) {
        m.ready = false;
        m.loaded = false;
        if (Session *s = _sessions.findById(m.clientId))
            s->state = rtnp::SessionState::Room;
    }
    std::cout << "[Lobby] room " << room.id << ": game over ("
              << (result.result == rtnp::GameResult::Victory ? "victory" : "defeat") << ")" << std::endl;
    broadcastState(room);
}

void rtype::Lobby::broadcastState(Room &room)
{
    rtnp::RoomState state{.roomId = room.id, .ownerClientId = room.ownerClientId, .maxPlayers = room.maxPlayers};

    for (auto const &m : room.members) {
        Session *s = _sessions.findById(m.clientId);
        state.members.push_back({.clientId = m.clientId, .slot = m.slot, .ready = m.ready, .name = s ? s->name : "?"});
    }
    sendToRoom(room, state);
}

void rtype::Lobby::sendToRoom(Room &room, rtnp::Message const &message)
{
    for (auto const &m : room.members) {
        if (Session *s = _sessions.findById(m.clientId))
            s->send(message);
    }
}

void rtype::Lobby::sendToSlot(std::uint8_t slot, rtnp::Message const &message)
{
    Room *room = activeRoom();

    if (!room)
        return;
    for (auto const &m : room->members) {
        if (m.slot != slot)
            continue;
        if (Session *s = _sessions.findById(m.clientId))
            s->send(message);
    }
}

void rtype::Lobby::deleteEmptyRooms()
{
    for (auto const &room : _rooms) {
        if (room.members.empty() && room.phase != Phase::Waiting)
            _game.stop();
    }
    std::erase_if(_rooms, [](Room const &room) {
        if (room.members.empty())
            std::cout << "[Lobby] room " << room.id << " deleted (empty)" << std::endl;
        return room.members.empty();
    });
}

rtype::Lobby::Room *rtype::Lobby::findRoom(std::uint16_t id)
{
    auto it = std::find_if(_rooms.begin(), _rooms.end(), [id](Room const &r) { return r.id == id; });

    return it == _rooms.end() ? nullptr : &*it;
}

rtype::Lobby::Room *rtype::Lobby::activeRoom()
{
    auto it = std::find_if(_rooms.begin(), _rooms.end(), [](Room const &r) { return r.phase != Phase::Waiting; });

    return it == _rooms.end() ? nullptr : &*it;
}

rtype::Lobby::Member *rtype::Lobby::findMember(Room &room, std::uint16_t clientId)
{
    auto it = std::find_if(room.members.begin(), room.members.end(),
        [clientId](Member const &m) { return m.clientId == clientId; });

    return it == room.members.end() ? nullptr : &*it;
}

std::optional<std::uint8_t> rtype::Lobby::freeSlot(Room const &room)
{
    for (std::uint8_t slot = 0; slot < rtnp::MAX_ROOM_PLAYERS; ++slot) {
        bool const taken = std::any_of(room.members.begin(), room.members.end(),
            [slot](Member const &m) { return m.slot == slot; });
        if (!taken)
            return slot;
    }
    return std::nullopt;
}

bool rtype::Lobby::allReady(Room const &room)
{
    return !room.members.empty()
        && std::all_of(room.members.begin(), room.members.end(), [](Member const &m) { return m.ready; });
}

bool rtype::Lobby::allLoaded(Room const &room)
{
    return !room.members.empty()
        && std::all_of(room.members.begin(), room.members.end(), [](Member const &m) { return m.loaded; });
}
