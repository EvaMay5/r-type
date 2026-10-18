/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SessionTable
*/

#ifndef SESSIONTABLE_HPP_
#define SESSIONTABLE_HPP_

#include <memory>
#include <random>
#include <vector>
#include "Session.hpp"

namespace rtype
{
    // Fixed-capacity table of sessions (at most rtnp::MAX_SESSIONS).
    class SessionTable
    {
    public:
        // nullptr when the server is full.
        Session *create(asio::ip::udp::endpoint const &endpoint, std::uint64_t nonce, std::string name,
            Session::Clock::time_point now);
        void remove(std::uint16_t clientId);

        Session *findByEndpoint(asio::ip::udp::endpoint const &endpoint);
        // Session binding: token AND source address must both match.
        Session *find(std::uint32_t token, asio::ip::udp::endpoint const &endpoint);
        Session *findById(std::uint16_t clientId);

        std::vector<std::unique_ptr<Session>> &all() { return _sessions; }
        bool isFull() const { return _sessions.size() >= rtnp::MAX_SESSIONS; }

    private:
        std::vector<std::unique_ptr<Session>> _sessions;
        std::uint16_t _nextClientId = 1;
        std::mt19937 _rng{std::random_device{}()};

        std::uint32_t newToken();
    };
}

#endif /* !SESSIONTABLE_HPP_ */
