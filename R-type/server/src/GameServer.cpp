/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameServer
*/

#include <algorithm>
#include <iostream>
#include "GameServer.hpp"
#include "NetworkManager.hpp"
#include "Protocol.hpp"

rtype::GameServer::GameServer(rengine::Engine &engine) :
    _engine(engine)
{}

rtype::GameServer::ClientRef rtype::GameServer::findClient(Endpoint const &endpoint)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [&endpoint](Client const &c) { return c.endpoint == endpoint; });
    if (it == _clients.end())
        return std::nullopt;
    return std::ref(*it);
}

rtype::GameServer::ClientRef rtype::GameServer::findClient(std::uint32_t id)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [id](Client const &c) { return c.id == id; });
    if (it == _clients.end())
        return std::nullopt;
    return std::ref(*it);
}

rtype::GameServer::ClientRef rtype::GameServer::addClient(Endpoint const &endpoint)
{
    if (_clients.size() >= net::MAX_CLIENTS)
        return std::nullopt;
    _clients.push_back(Client{
        .endpoint = endpoint,
        .id = _nextClientId++,
        .lastSequence = std::nullopt,
        .lastSeen = Clock::now(),
    });
    std::cout << "[Server] " << endpoint << " connected as client " << _clients.back().id << " ("
              << _clients.size() << "/" << net::MAX_CLIENTS << ")" << std::endl;
    return std::ref(_clients.back());
}

void rtype::GameServer::removeClient(Endpoint const &endpoint)
{
    auto it = std::find_if(_clients.begin(), _clients.end(),
                           [&endpoint](Client const &c) { return c.endpoint == endpoint; });
    if (it == _clients.end())
        return;
    _clients.erase(it);
    std::cout << "[Server] " << endpoint << " left (" << _clients.size() << "/" << net::MAX_CLIENTS
              << ")" << std::endl;
}

void rtype::GameServer::removeTimedOutClients()
{
    auto const now = Clock::now();
    std::vector<Endpoint> timedOut;

    for (auto const &client : _clients)
        if (now - client.lastSeen > CLIENT_TIMEOUT)
            timedOut.push_back(client.endpoint);
    for (auto const &endpoint : timedOut)
        removeClient(endpoint);
}

void rtype::GameServer::sendTo(Endpoint const &endpoint, std::span<const std::uint8_t> data)
{
    _engine.getModule<rengine::NetworkManager>().sendTo(data, endpoint);
}

void rtype::GameServer::broadcast(std::span<const std::uint8_t> data)
{
    for (auto const &client : _clients)
        sendTo(client.endpoint, data);
}
