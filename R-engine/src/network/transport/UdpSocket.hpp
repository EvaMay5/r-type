/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** UdpSocket
*/

#ifndef UDPSOCKET_HPP_
#define UDPSOCKET_HPP_

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "NetAddress.hpp"

namespace rengine::net
{
    struct Datagram {
        NetAddress from;
        std::vector<std::uint8_t> data;
    };

    // UDP socket served by its own I/O thread (Asio), so the game loop never
    // blocks on the network. Received datagrams wait in a bounded queue until
    // the game thread calls poll(); send() hands the datagram to the I/O
    // thread. Every method is meant to be called from the game thread.
    class UdpSocket
    {
    public:
        static constexpr std::size_t MAX_QUEUED_DATAGRAMS = 4096;

        UdpSocket();
        ~UdpSocket();
        UdpSocket(UdpSocket const &) = delete;
        UdpSocket &operator=(UdpSocket const &) = delete;

        // Binds to `port` on every interface (0 = any free port) and starts the I/O thread.
        bool open(std::uint16_t port = 0);
        // Sends what was queued so far, then stops the I/O thread.
        void close();
        bool isOpen() const;

        void send(NetAddress const &to, std::vector<std::uint8_t> datagram);
        std::optional<Datagram> poll();

        // Datagrams dropped because the receive queue was full.
        std::size_t dropped() const;

        // Blocking DNS resolution (IPv4).
        static std::optional<NetAddress> resolve(std::string const &host, std::string const &port);

    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;
    };
}

#endif /* !UDPSOCKET_HPP_ */
