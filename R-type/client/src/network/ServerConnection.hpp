/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerConnection
*/

#ifndef SERVERCONNECTION_HPP_
#define SERVERCONNECTION_HPP_

#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include "Connection.hpp"
#include "Messages.hpp"
#include "NetworkManager.hpp"
#include "Packet.hpp"

namespace rtype
{
    // Client side of RTNP: handshake (section 5), then a Connection to the
    // server. Applies the same validation pipeline as the server to every
    // datagram it receives, and mirrors the session state.
    class ServerConnection
    {
    public:
        using Clock = rtnp::Connection::Clock;
        using TimePoint = Clock::time_point;

        static constexpr std::chrono::milliseconds HANDSHAKE_RESEND{250};
        static constexpr std::chrono::seconds HANDSHAKE_TIMEOUT{5};

        enum class Status { Idle, Connecting, Connected, Closed };

        explicit ServerConnection(rengine::NetworkManager &net) : _net(net) {}

        bool connect(std::string const &host, std::string const &port, std::string name);
        // Receives, resends the handshake, runs the Connection and sends. Once per tick.
        void update(TimePoint now);
        // Next message allowed in the current state. Reliable messages that
        // arrive in a state where they no longer apply are acked and skipped.
        std::optional<rtnp::Message> poll();
        void send(rtnp::Message const &message);
        // Sends DISCONNECT 3 times, 50 ms apart (blocks ~100 ms).
        void disconnect(rtnp::Reason reason = rtnp::Reason::Quit);

        Status status() const { return _status; }
        // Why the connection ended (handshake failure, reject, kick, timeout).
        std::string const &closeReason() const { return _closeReason; }
        rtnp::SessionState state() const { return _state; }
        void setState(rtnp::SessionState state) { _state = state; }
        std::uint16_t clientId() const { return _clientId; }
        std::string const &name() const { return _name; }

    private:
        rengine::NetworkManager &_net;
        Status _status = Status::Idle;
        std::string _closeReason;
        std::string _name;
        rtnp::SessionState _state = rtnp::SessionState::Handshake;

        // Handshake
        std::uint64_t _nonce = 0;
        std::optional<std::uint64_t> _cookie;
        TimePoint _handshakeStart{};
        TimePoint _lastHandshakeSend{};

        std::optional<rtnp::Connection> _connection;
        std::uint16_t _clientId = 0;

        void handleDatagram(std::span<const std::uint8_t> data, TimePoint now);
        void handleHandshake(rtnp::Message const &message, TimePoint now);
        void sendHandshake(TimePoint now);
        void sendRaw(std::vector<std::uint8_t> const &datagram);
        void closeWith(std::string reason);
    };
}

#endif /* !SERVERCONNECTION_HPP_ */
