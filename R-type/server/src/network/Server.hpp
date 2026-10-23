/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Server
*/

#ifndef SERVER_HPP_
#define SERVER_HPP_

#include <atomic>
#include <chrono>
#include <cstdint>
#include <span>
#include <vector>
#include "Engine.hpp"
#include "NetworkManager.hpp"
#include "Packet.hpp"
#include "HandshakeGuard.hpp"
#include "SessionTable.hpp"
#include "Lobby.hpp"
#include "Game.hpp"

namespace rtype
{
    // Headless authoritative server: one UDP socket, the RTNP validation
    // pipeline (section 8), sessions, the lobby and the game, ticked at 60 Hz.
    class Server
    {
    public:
        using Clock = Session::Clock;
        using TimePoint = Clock::time_point;

        static constexpr int MAX_MALFORMED = 50;
        static constexpr std::chrono::seconds MALFORMED_WINDOW{10};
        static constexpr int MAX_PACKETS_PER_SECOND = 240;
        static constexpr int MAX_FLOOD_SECONDS = 2;
        static constexpr int FAREWELL_COPIES = 3;
        static constexpr std::chrono::milliseconds FAREWELL_INTERVAL{50};

        explicit Server(std::uint16_t port);

        // Binds the socket and runs until requestStop().
        bool run();
        // Async-signal-safe: only sets a flag read by the next tick.
        static void requestStop() { _stopRequested = true; }

        // Run by NetworkReceiveSystem / NetworkSendSystem.
        void receive(TimePoint now);
        void deliver(TimePoint now);
        void flush(TimePoint now);

    private:
        // DISCONNECT is sent 3 times, 50 ms apart (section 5).
        struct Farewell {
            asio::ip::udp::endpoint endpoint;
            std::vector<std::uint8_t> datagram;
            int remaining;
            TimePoint next;
        };

        struct PendingClose {
            std::uint16_t clientId;
            rtnp::Reason reason;
            bool notify;
        };

        static inline std::atomic<bool> _stopRequested = false;

        std::uint16_t _port;
        rengine::Engine _engine;
        SessionTable _sessions;
        HandshakeGuard _guard;
        Game _game;
        Lobby _lobby;
        std::vector<Farewell> _farewells;
        std::vector<PendingClose> _closing;
        bool _stopping = false;

        void tick();
        void handleDatagram(asio::ip::udp::endpoint const &from, std::span<const std::uint8_t> data, TimePoint now);
        void handleHandshake(asio::ip::udp::endpoint const &from, rtnp::RawPacket const &raw, TimePoint now);
        void handleVersionMismatch(asio::ip::udp::endpoint const &from, rtnp::RawPacket const &raw,
            std::span<const std::uint8_t> data, TimePoint now);
        void dispatch(Session &session, rtnp::Message const &message, TimePoint now);
        void maintain(TimePoint now);
        void processCloses(TimePoint now);
        void sendFarewells(TimePoint now);
        void beginShutdown(TimePoint now);

        void noteMalformed(Session &session, TimePoint now);
        void notePacket(Session &session, TimePoint now);
        void close(Session &session, rtnp::Reason reason, bool notify);
        void sendAccept(Session const &session);
        void sendTo(asio::ip::udp::endpoint const &to, std::vector<std::uint8_t> const &datagram);
    };
}

#endif /* !SERVER_HPP_ */
