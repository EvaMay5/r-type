/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** UdpSocket
*/

#include <array>
#include <iostream>
#include <thread>
#include <asio.hpp>
#include "UdpSocket.hpp"
#include "BoundedQueue.hpp"
#include "Protocol.hpp"

using asio::ip::udp;

namespace
{
    udp::endpoint toEndpoint(rengine::net::NetAddress const &address)
    {
        return udp::endpoint(asio::ip::address_v4(address.ip), address.port);
    }

    rengine::net::NetAddress fromEndpoint(udp::endpoint const &endpoint)
    {
        return {endpoint.address().to_v4().to_uint(), endpoint.port()};
    }
}

struct rengine::net::UdpSocket::Impl {
    asio::io_context io;
    udp::socket socket{io};
    std::optional<asio::executor_work_guard<asio::io_context::executor_type>> work;
    std::thread thread;
    std::array<std::uint8_t, RECEIVE_BUFFER_SIZE> buffer{};
    udp::endpoint sender;
    BoundedQueue<Datagram> inbound{MAX_QUEUED_DATAGRAMS};
    bool open = false;

    // Runs on the I/O thread only.
    void startReceive()
    {
        socket.async_receive_from(asio::buffer(buffer), sender, [this](asio::error_code const &error, std::size_t size) {
            if (error == asio::error::operation_aborted || !socket.is_open())
                return;
            // Other errors (e.g. ICMP "port unreachable" reported by Windows
            // after sending to a closed client) must not stop the server.
            if (!error && size > 0)
                inbound.push(Datagram{fromEndpoint(sender), std::vector<std::uint8_t>(buffer.begin(), buffer.begin() + size)});
            startReceive();
        });
    }
};

rengine::net::UdpSocket::UdpSocket() : _impl(std::make_unique<Impl>())
{}

rengine::net::UdpSocket::~UdpSocket()
{
    close();
}

bool rengine::net::UdpSocket::open(std::uint16_t port)
{
    asio::error_code ec;

    close();
    _impl->socket.open(udp::v4(), ec);
    if (!ec)
        _impl->socket.bind(udp::endpoint(udp::v4(), port), ec);
    if (ec) {
        std::cerr << "[Network] cannot open UDP port " << port << ": " << ec.message() << std::endl;
        _impl->socket.close(ec);
        return false;
    }
    _impl->io.restart();
    _impl->work.emplace(asio::make_work_guard(_impl->io));
    _impl->startReceive();
    _impl->thread = std::thread([this] { _impl->io.run(); });
    _impl->open = true;
    return true;
}

void rengine::net::UdpSocket::close()
{
    if (!_impl->open)
        return;
    // Handlers run in order: the sends posted before are done before closing.
    asio::post(_impl->io, [impl = _impl.get()] {
        asio::error_code ec;
        impl->socket.close(ec);
    });
    _impl->work.reset();
    if (_impl->thread.joinable())
        _impl->thread.join();
    _impl->inbound.clear();
    _impl->open = false;
}

bool rengine::net::UdpSocket::isOpen() const
{
    return _impl->open;
}

void rengine::net::UdpSocket::send(NetAddress const &to, std::vector<std::uint8_t> datagram)
{
    if (!_impl->open || datagram.empty() || datagram.size() > MAX_DATAGRAM_SIZE)
        return;
    asio::post(_impl->io, [impl = _impl.get(), to, datagram = std::move(datagram)] {
        asio::error_code ec;
        // A UDP send only waits when the kernel buffer is full, and this runs
        // on the I/O thread: the game loop never waits for it.
        impl->socket.send_to(asio::buffer(datagram), toEndpoint(to), 0, ec);
    });
}

std::optional<rengine::net::Datagram> rengine::net::UdpSocket::poll()
{
    return _impl->inbound.pop();
}

std::size_t rengine::net::UdpSocket::dropped() const
{
    return _impl->inbound.dropped();
}

std::optional<rengine::net::NetAddress> rengine::net::UdpSocket::resolve(std::string const &host, std::string const &port)
{
    asio::io_context io;
    udp::resolver resolver(io);
    asio::error_code ec;
    auto results = resolver.resolve(udp::v4(), host, port, ec);

    if (ec || results.empty()) {
        std::cerr << "[Network] cannot resolve " << host << ":" << port << ": " << ec.message() << std::endl;
        return std::nullopt;
    }
    return fromEndpoint(*results.begin());
}
