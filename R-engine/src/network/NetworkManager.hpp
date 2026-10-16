/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkManager
*/

#ifndef NETWORKMANAGER_HPP_
    #define NETWORKMANAGER_HPP_
    #define MAX_PACKET_SIZE 1400

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <asio.hpp>

namespace rengine
{
    class Engine;

    using asio::ip::udp;
    
    struct Packet {
        udp::endpoint sender;
        std::vector<std::uint8_t> data;
    };

    class NetworkManager
    {
    public:
        NetworkManager(Engine &engine) : _engine(engine) {};
        ~NetworkManager();
        NetworkManager(const NetworkManager &) = delete;
        NetworkManager &operator=(const NetworkManager &) = delete;
        NetworkManager(NetworkManager &&) = delete;
        NetworkManager &operator=(NetworkManager &&) = delete;

        void startup() {};
        void shutdown() {disconnect();};

        bool connect(const std::string &host, const std::string &port);
        bool host(std::uint16_t port);
        void disconnect();
        void update();
    
        void send(std::span<const std::uint8_t> data);
        void sendTo(std::span<const std::uint8_t> data, const udp::endpoint &target);

        std::optional<Packet> pollPacket();
        bool isOpen() const { return _socket.is_open(); }

    private:
        Engine &_engine;

        void startReceive();
        void handleReceive(const std::error_code &error, std::size_t _bytesTransfered);

        asio::io_context _io_context;
        udp::socket _socket{_io_context};
        udp::endpoint _endpoint;
        udp::endpoint _remote_endpoint;
        std::array<char, MAX_PACKET_SIZE> _buffer;
        std::deque<Packet> _incoming;
    };
}

#endif /* !NETWORKMANAGER_HPP_ */
