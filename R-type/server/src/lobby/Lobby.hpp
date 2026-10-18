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
#include <optional>
#include <string>
#include <vector>
#include "Messages.hpp"
#include "Session.hpp"
#include "SessionTable.hpp"
#include "Game.hpp"

namespace rtype
{
    // Rooms and their lifecycle (section 7.2): create / join / leave / ready,
    // GAME_START, waiting for GAME_LOADED, and back to the room on GAME_OVER.
    class Lobby
    {
    public:
        using Clock = Session::Clock;

        // The engine has a single registry, so only one Game can run at a time.
        // Raise this once each Game owns its own world.
        static constexpr std::size_t MAX_HOSTED_ROOMS = 1;
        static constexpr std::chrono::seconds LOADING_TIMEOUT{10};

        Lobby(SessionTable &sessions, Game &game);

        // Lobby and game messages, already checked against the session state.
        // Returns false if the message is malformed in context.
        bool handle(Session &session, rtnp::Message const &message);
        // ROOM_LEAVE, disconnect or timeout: the session leaves its room.
        void leave(Session &session);
        // Loading timeout and end of game. Once per tick.
        void update(Clock::time_point now);

    private:
        enum class Phase { Waiting, Loading, InGame };

        struct Member {
            std::uint16_t clientId;
            std::uint8_t slot;
            bool ready = false;
            bool loaded = false;
        };

        struct Room {
            std::uint16_t id;
            std::string name;
            std::uint8_t maxPlayers;
            std::uint16_t ownerClientId;
            std::vector<Member> members;
            Phase phase = Phase::Waiting;
            Clock::time_point loadingSince{};
        };

        SessionTable &_sessions;
        Game &_game;
        std::vector<Room> _rooms;
        std::uint16_t _nextRoomId = 1;

        void leaveRoom(Session &session);
        void sendRoomList(Session &session);
        void createRoom(Session &session, rtnp::RoomCreate const &request);
        void joinRoom(Session &session, rtnp::RoomJoin const &request);
        void setReady(Session &session, bool ready);
        void gameLoaded(Session &session);

        void addMember(Room &room, Session &session);
        void removeMember(Room &room, std::uint16_t clientId);
        void startLoading(Room &room);
        void startGame(Room &room);
        void endGame(Room &room, rtnp::GameOver const &result);
        void broadcastState(Room &room);
        void sendToRoom(Room &room, rtnp::Message const &message);
        void sendToSlot(std::uint8_t slot, rtnp::Message const &message);
        void deleteEmptyRooms();

        Room *findRoom(std::uint16_t id);
        Room *activeRoom();
        Member *findMember(Room &room, std::uint16_t clientId);
        static std::optional<std::uint8_t> freeSlot(Room const &room);
        static bool allReady(Room const &room);
        static bool allLoaded(Room const &room);
    };
}

#endif /* !LOBBY_HPP_ */
