/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Client
*/

#ifndef CLIENT_HPP_
#define CLIENT_HPP_

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <SFML/Window/Keyboard.hpp>
#include "Engine.hpp"
#include "Messages.hpp"
#include "ServerConnection.hpp"
#include "WorldMirror.hpp"

namespace rtype
{
    struct ClientOptions {
        std::string host = "127.0.0.1";
        std::string port = "4242";
        std::string name = "Player";
    };

    // The R-Type client: renders what the server says and sends only inputs.
    // Lobby flow: join the waiting room (or create it), Enter toggles ready,
    // the game starts when everyone is ready, GAME_OVER goes back to the room.
    class Client
    {
    public:
        static constexpr std::chrono::seconds ROOM_LIST_RETRY{2};

        explicit Client(ClientOptions options);
        int run();

    private:
        ClientOptions _options;
        rengine::Engine _engine;
        ServerConnection _server;
        WorldMirror _world;

        // Lobby
        std::optional<rtnp::RoomState> _room;
        std::optional<ServerConnection::TimePoint> _nextRoomListRequest;
        // Game
        std::uint8_t _slot = 0;
        bool _receivedSnapshot = false;
        std::uint32_t _nextInputSeq = 1;
        std::deque<rtnp::InputFrame> _inputHistory;
        std::array<std::optional<rtnp::PlayerStatus>, rtnp::MAX_ROOM_PLAYERS> _statuses;
        std::uint32_t _wave = 0;
        std::string _banner;
        std::string _title;

        void tick();
        void handle(rtnp::Message const &message);
        void onRoomList(rtnp::RoomList const &list);
        void onRoomState(rtnp::RoomState const &state);
        void onGameStart(rtnp::GameStart const &start);
        void onGameOver(rtnp::GameOver const &over);
        void onError(rtnp::Error const &error);
        void onKeyPressed(sf::Keyboard::Key key);
        void requestRoomList(std::chrono::milliseconds delay);
        void backToLobby();
        void sendInput();
        void updateTitle();
        bool isReady() const;
    };
}

#endif /* !CLIENT_HPP_ */
