/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SessionTable
*/

#include <algorithm>
#include "SessionTable.hpp"

rtype::Session *rtype::SessionTable::create(asio::ip::udp::endpoint const &endpoint, std::uint64_t nonce,
    std::string name, Session::Clock::time_point now)
{
    if (isFull())
        return nullptr;
    std::uint16_t id = _nextClientId++;
    if (_nextClientId == 0)
        _nextClientId = 1;
    _sessions.push_back(std::make_unique<Session>(id, newToken(), endpoint, nonce, std::move(name), now));
    return _sessions.back().get();
}

void rtype::SessionTable::remove(std::uint16_t clientId)
{
    std::erase_if(_sessions, [clientId](auto const &s) { return s->clientId == clientId; });
}

rtype::Session *rtype::SessionTable::findByEndpoint(asio::ip::udp::endpoint const &endpoint)
{
    for (auto &s : _sessions) {
        if (s->endpoint == endpoint)
            return s.get();
    }
    return nullptr;
}

rtype::Session *rtype::SessionTable::find(std::uint32_t token, asio::ip::udp::endpoint const &endpoint)
{
    Session *s = findByEndpoint(endpoint);

    return (s && s->token() == token) ? s : nullptr;
}

rtype::Session *rtype::SessionTable::findById(std::uint16_t clientId)
{
    for (auto &s : _sessions) {
        if (s->clientId == clientId)
            return s.get();
    }
    return nullptr;
}

std::uint32_t rtype::SessionTable::newToken()
{
    std::uniform_int_distribution<std::uint32_t> dist(1, UINT32_MAX);

    while (true) {
        std::uint32_t const token = dist(_rng);
        bool const used = std::any_of(_sessions.begin(), _sessions.end(),
            [token](auto const &s) { return s->token() == token; });
        if (!used)
            return token;
    }
}
