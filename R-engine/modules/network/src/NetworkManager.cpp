/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkManager
*/

#include "NetworkManager.hpp"
#include "Engine.hpp"
#include <iostream>
#include <memory>

rengine::NetworkManager::~NetworkManager()
{
    disconnect();
}

bool rengine::NetworkManager::connect(const std::string &host, const std::string &port)
{
    asio::error_code ec;
    udp::resolver resolver(_io_context);

    if (_socket.is_open())
        disconnect();
    auto results = resolver.resolve(udp::v4(), host, port, ec);
    if (ec || results.empty()) {
        std::cerr << "[Network] resolve failed: " << ec.message() << std::endl;
        return false;
    }
    _endpoint = *results.begin();

    _socket.open(udp::v4(), ec);
    if (ec) {
        std::cerr << "[Network] open failed: " << ec.message() << std::endl;
        return false;
    }
    _socket.bind(udp::endpoint(udp::v4(), 0), ec);
    if (ec) {
        std::cerr << "[Network] bind failed: " << ec.message() << std::endl;
        _socket.close();
        return false;
    }
    startReceive();
    return true;
}

bool rengine::NetworkManager::host(std::uint16_t port)
{
    asio::error_code ec;

    if (_socket.is_open())
        disconnect();
    _socket.open(udp::v4(), ec);
    if (ec) {
        std::cerr << "[Network] open failed: " << ec.message() << std::endl;
        return false;
    }
    _socket.bind(udp::endpoint(udp::v4(), port), ec);
    if (ec) {
        std::cerr << "[Network] bind on port " << port << " failed: " << ec.message() << std::endl;
        _socket.close();
        return false;
    }
    startReceive();
    return true;
}

void rengine::NetworkManager::disconnect()
{
    asio::error_code ec;

    if (!_socket.is_open())
        return;
    _socket.cancel(ec);
    _socket.close(ec);
    _io_context.poll();
    _io_context.restart();
    _incoming.clear();
}

void rengine::NetworkManager::update()
{
    if (_io_context.stopped())
        _io_context.restart();
    _io_context.poll();
}

void rengine::NetworkManager::send(std::span<const std::uint8_t> data)
{
    sendTo(data, _endpoint);
}

void rengine::NetworkManager::sendTo(std::span<const std::uint8_t> data,
                                     const udp::endpoint &target)
{
    if (!_socket.is_open() || data.size() > MAX_SEND_SIZE)
        return;
    auto payload = std::make_shared<std::vector<std::uint8_t>>(data.begin(), data.end());
    _socket.async_send_to(
        asio::buffer(*payload), target, [payload](const asio::error_code &error, std::size_t) {
            if (error && error != asio::error::operation_aborted)
                std::cerr << "[Network] send failed: " << error.message() << std::endl;
        });
}

std::optional<rengine::Packet> rengine::NetworkManager::pollPacket()
{
    if (_incoming.empty())
        return std::nullopt;
    Packet packet = std::move(_incoming.front());
    _incoming.pop_front();
    return packet;
}

void rengine::NetworkManager::startReceive()
{
    _socket.async_receive_from(asio::buffer(_buffer), _remote_endpoint,
                               [this](const asio::error_code &error, std::size_t bytesTransferred) {
                                   handleReceive(error, bytesTransferred);
                               });
}

void rengine::NetworkManager::handleReceive(const asio::error_code &error,
                                            std::size_t bytesTransferred)
{
    if (error == asio::error::operation_aborted)
        return;
    if (!error && _incoming.size() < MAX_QUEUED_PACKETS) {
        _incoming.push_back(
            Packet{_remote_endpoint,
                   std::vector<std::uint8_t>(_buffer.begin(), _buffer.begin() + bytesTransferred)});
    } else if (error) {
        std::cerr << "[Network] receive error: " << error.message() << std::endl;
    }
    if (_socket.is_open())
        startReceive();
}
