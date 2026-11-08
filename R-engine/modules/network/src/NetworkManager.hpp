/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkManager
*/

#ifndef NETWORKMANAGER_HPP_
#define NETWORKMANAGER_HPP_

#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <asio.hpp>
#include "IModule.hpp"

namespace rengine {
    class Engine;

    using asio::ip::udp;

    struct Packet
    {
        udp::endpoint sender;
        std::vector<std::uint8_t> data;
    };

    class NetworkManager : public IModule
    {
    public:
        static constexpr std::size_t RECEIVE_BUFFER_SIZE = 1500;
        static constexpr std::size_t MAX_SEND_SIZE = 1400;
        static constexpr std::size_t MAX_QUEUED_PACKETS = 4096;
        static constexpr auto WARNING_INTERVAL = std::chrono::seconds(1);

        NetworkManager(Engine &engine) :
            _engine(engine)
        {}
        ~NetworkManager() override;
        NetworkManager(const NetworkManager &) = delete;
        NetworkManager &operator=(const NetworkManager &) = delete;
        NetworkManager(NetworkManager &&) = delete;
        NetworkManager &operator=(NetworkManager &&) = delete;

        void preTick() override { update(); }
        void shutdown() override { disconnect(); }

        bool connect(const std::string &host, const std::string &port);
        bool host(std::uint16_t port);
        void disconnect();
        void update();

        void send(std::span<const std::uint8_t> data);
        void sendTo(std::span<const std::uint8_t> data, const udp::endpoint &target);

        std::optional<Packet> pollPacket();
        bool isOpen() const { return _socket.is_open(); }
        udp::endpoint const &remoteEndpoint() const { return _endpoint; }

    private:
        enum class Warning
        {
            SendTooBig,
            SendFailed,
            QueueFull,
            ReceiveFailed,
            Count,
        };

        struct WarningState
        {
            std::chrono::steady_clock::time_point next{};
            std::size_t suppressed = 0;
        };

        Engine &_engine;

        void warn(Warning kind, std::string const &message);
        void startReceive();
        void handleReceive(const std::error_code &error, std::size_t _bytesTransfered);

        asio::io_context _io_context;
        udp::socket _socket{_io_context};
        udp::endpoint _endpoint;
        udp::endpoint _remote_endpoint;
        std::array<std::uint8_t, RECEIVE_BUFFER_SIZE> _buffer;
        std::deque<Packet> _incoming;
        std::array<WarningState, static_cast<std::size_t>(Warning::Count)> _warnings{};
    };
}

#endif /* !NETWORKMANAGER_HPP_ */
