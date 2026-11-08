/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Lobby
*/

#ifndef LOBBY_HPP_
#define LOBBY_HPP_

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>
#include "GameServer.hpp"
#include "Protocol.hpp"
#include "World.hpp"

namespace rtype {
    class Lobby
    {
    public:
        static constexpr std::size_t MAX_HOSTED_ROOMS = 8;
        static constexpr auto STATE_INTERVAL = std::chrono::milliseconds(500);

        explicit Lobby(GameServer &server);

        void sendRoomList(GameServer::Client const &client);
        void createRoom(GameServer::Client &client, net::RoomCreatePacket const &request);
        void joinRoom(GameServer::Client &client, net::RoomJoinPacket const &request);
        void leaveRoom(GameServer::Client &client);
        void setReady(GameServer::Client &client, bool ready);
        void selectLevel(GameServer::Client &client, std::uint8_t level);
        void pushInput(GameServer::Client const &client, net::InputPacket const &input);
        void update();
        void endGame(std::uint16_t roomId);
        void onSceneChanged(std::uint16_t roomId);

    private:
        struct Member
        {
            std::uint32_t clientId;
            std::uint8_t slot;
            bool ready = false;
        };

        struct Room
        {
            std::uint16_t id;
            std::uint8_t maxPlayers;
            std::uint32_t ownerClientId;
            std::vector<Member> members;
            net::RoomPhase phase = net::RoomPhase::Waiting;
            std::unique_ptr<World> world;
            std::uint8_t level = 1;
        };

        GameServer &_server;
        std::vector<Room> _rooms;
        std::uint16_t _nextRoomId = 1;
        GameServer::Clock::time_point _nextBroadcast{};

        using RoomRef = std::optional<std::reference_wrapper<Room>>;

        RoomRef findRoom(std::uint16_t id);
        RoomRef roomOf(std::uint32_t clientId);
        std::uint16_t allocateRoomId();
        void addMember(Room &room, GameServer::Client &client);
        void removeMember(Room &room, std::uint32_t clientId);
        void startGame(Room &room);
        void sendState(Room const &room);
        void sendError(GameServer::Client const &client, net::RoomErrorCode code);
        static std::optional<std::uint8_t> freeSlot(Room const &room);
        static bool allReady(Room const &room);
    };
}

#endif /* !LOBBY_HPP_ */
