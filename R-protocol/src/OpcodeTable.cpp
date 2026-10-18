/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** OpcodeTable
*/

#include <array>
#include <stdexcept>
#include "OpcodeTable.hpp"

namespace
{
    using rtnp::Direction;
    using rtnp::Opcode;
    using rtnp::SessionState;
    using rtnp::stateBit;

    constexpr std::uint8_t HANDSHAKE = stateBit(SessionState::Handshake);
    constexpr std::uint8_t LOBBY = stateBit(SessionState::Lobby);
    constexpr std::uint8_t ROOM = stateBit(SessionState::Room);
    constexpr std::uint8_t LOADING = stateBit(SessionState::Loading);
    constexpr std::uint8_t IN_GAME = stateBit(SessionState::InGame);
    constexpr std::uint8_t CONNECTED = LOBBY | ROOM | LOADING | IN_GAME;

    constexpr std::array<rtnp::OpcodeInfo, 25> TABLE = {{
        {Opcode::ConnectRequest, "CONNECT_REQUEST", Direction::ToServer, false, HANDSHAKE, 64, 64},
        {Opcode::ConnectChallenge, "CONNECT_CHALLENGE", Direction::ToClient, false, HANDSHAKE, 16, 16},
        {Opcode::ConnectResponse, "CONNECT_RESPONSE", Direction::ToServer, false, HANDSHAKE, 64, 64},
        {Opcode::ConnectAccept, "CONNECT_ACCEPT", Direction::ToClient, false, HANDSHAKE, 16, 16},
        {Opcode::ConnectReject, "CONNECT_REJECT", Direction::ToClient, false, HANDSHAKE, 9, 9},
        {Opcode::Disconnect, "DISCONNECT", Direction::Both, false, CONNECTED, 1, 1},
        {Opcode::Ping, "PING", Direction::Both, false, CONNECTED, 8, 8},
        {Opcode::Pong, "PONG", Direction::Both, false, CONNECTED, 8, 8},
        {Opcode::Ack, "ACK", Direction::Both, false, CONNECTED, 0, 0},
        {Opcode::Error, "ERROR", Direction::ToClient, true, CONNECTED, 2, 2},
        {Opcode::RoomListRequest, "ROOM_LIST_REQUEST", Direction::ToServer, true, LOBBY, 0, 0},
        {Opcode::RoomList, "ROOM_LIST", Direction::ToClient, true, LOBBY, 1, 481},
        {Opcode::RoomCreate, "ROOM_CREATE", Direction::ToServer, true, LOBBY, 3, 26},
        {Opcode::RoomJoin, "ROOM_JOIN", Direction::ToServer, true, LOBBY, 2, 2},
        {Opcode::RoomLeave, "ROOM_LEAVE", Direction::ToServer, true, ROOM | LOADING | IN_GAME, 0, 0},
        // Also LOBBY: it is the reply to ROOM_CREATE / ROOM_JOIN, which moves
        // the client from LOBBY to ROOM.
        {Opcode::RoomState, "ROOM_STATE", Direction::ToClient, true, LOBBY | ROOM, 12, 90},
        {Opcode::PlayerReady, "PLAYER_READY", Direction::ToServer, true, ROOM, 1, 1},
        {Opcode::GameStart, "GAME_START", Direction::ToClient, true, ROOM, 12, 27},
        {Opcode::GameLoaded, "GAME_LOADED", Direction::ToServer, true, LOADING, 0, 0},
        {Opcode::PlayerInput, "PLAYER_INPUT", Direction::ToServer, false, IN_GAME, 6, 41},
        {Opcode::WorldSnapshot, "WORLD_SNAPSHOT", Direction::ToClient, false, IN_GAME, 12, 1164},
        {Opcode::EntityDestroy, "ENTITY_DESTROY", Direction::ToClient, true, IN_GAME, 6, 1001},
        {Opcode::PlayerStatus, "PLAYER_STATUS", Direction::ToClient, true, IN_GAME, 7, 7},
        {Opcode::GameEvent, "GAME_EVENT", Direction::ToClient, true, IN_GAME, 5, 5},
        {Opcode::GameOver, "GAME_OVER", Direction::ToClient, true, IN_GAME, 7, 22},
    }};
}

const rtnp::OpcodeInfo *rtnp::findOpcode(std::uint8_t raw)
{
    for (auto const &info : TABLE) {
        if (static_cast<std::uint8_t>(info.opcode) == raw)
            return &info;
    }
    return nullptr;
}

rtnp::OpcodeInfo const &rtnp::opcodeInfo(Opcode opcode)
{
    const OpcodeInfo *info = findOpcode(static_cast<std::uint8_t>(opcode));

    if (!info)
        throw std::invalid_argument("rtnp::opcodeInfo: unknown opcode");
    return *info;
}
