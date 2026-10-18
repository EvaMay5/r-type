/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetClient
*/

#ifndef NETCLIENT_HPP_
#define NETCLIENT_HPP_

#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include "ClientReplication.hpp"
#include "Connection.hpp"
#include "EngineMessages.hpp"
#include "MessageRegistry.hpp"
#include "UdpSocket.hpp"

namespace rengine
{
    class Engine;

    // Client side of the network, owned by the Engine.
    //
    //     engine.getNetClient().connect("127.0.0.1", "4242", "Alice");
    //     bus.subscribe<rengine::ConnectedToServer>(...);
    //     bus.subscribe<rengine::DisconnectedFromServer>(...);
    //
    // Once connected it sends the local actions (InputManager::getActions)
    // every tick and mirrors the server's replicated entities.
    class NetClient
    {
    public:
        using Clock = net::Connection::Clock;

        enum class Status { Disconnected, Connecting, Connected };

        static constexpr std::chrono::milliseconds HANDSHAKE_RESEND{250};
        static constexpr std::chrono::seconds HANDSHAKE_TIMEOUT{5};
        static constexpr int FAREWELL_COPIES = 3;

        explicit NetClient(Engine &engine);
        ~NetClient();
        NetClient(NetClient const &) = delete;
        NetClient &operator=(NetClient const &) = delete;

        // Starts the handshake; the result comes as ConnectedToServer or
        // DisconnectedFromServer. False only if the address cannot be resolved.
        bool connect(std::string const &host, std::string const &port, std::string const &name = "Player");
        void disconnect();

        Status status() const { return _status; }
        bool isConnected() const { return _status == Status::Connected; }
        PeerId self() const { return _self; }

        template <class T>
        void send(T const &message)
        {
            auto const &info = _messages.info<T>();
            sendRaw(info.id, _messages.encode(message), info.reliability == Reliability::Reliable);
        }
        void sendRaw(std::uint8_t msgId, std::span<const std::uint8_t> payload, bool reliable);

        // Where the actions sent each tick come from (default: the keyboard
        // through InputManager::getActions()).
        void setInputSource(std::function<std::uint32_t()> source) { _inputSource = std::move(source); }

        std::chrono::milliseconds rtt() const;
        net::NetStats stats() const;
        // Estimated current server tick (fractional), for interpolation.
        double serverTime() const;
        ClientReplication &replication() { return _replication; }

        // Called by the Engine at the start and at the end of every tick.
        void beginTick();
        void endTick();

    private:
        Engine &_engine;
        MessageRegistry &_messages;
        net::UdpSocket _socket;
        ClientReplication _replication;
        Status _status = Status::Disconnected;
        net::NetAddress _server;
        std::string _name;
        std::uint64_t _nonce = 0;
        Clock::time_point _handshakeStart{};
        Clock::time_point _lastRequest{};
        std::optional<net::Connection> _connection;
        net::NetStats _closedStats;
        PeerId _self = NO_PEER;

        std::function<std::uint32_t()> _inputSource;
        std::uint32_t _nextInputSeq = 1;
        std::deque<net::InputFrame> _inputHistory;

        Clock::time_point _epoch = Clock::now();
        bool _hasClockOffset = false;
        double _clockOffset = 0.0;

        void handleDatagram(net::Datagram const &datagram, Clock::time_point now);
        void dispatch(net::Connection::Message const &message);
        void sendRequest(Clock::time_point now);
        void sendInput(Clock::time_point now);
        void flush();
        void close(DisconnectReason reason, bool notify);
        double localTicks(Clock::time_point now) const;
    };
}

#endif /* !NETCLIENT_HPP_ */
