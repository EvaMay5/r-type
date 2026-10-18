/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Session
*/

#ifndef SESSION_HPP_
#define SESSION_HPP_

#include <cstdint>
#include <string>
#include <asio.hpp>
#include "Connection.hpp"
#include "Messages.hpp"
#include "Protocol.hpp"

namespace rtype
{
    // One connected client, created after a valid CONNECT_RESPONSE (section 5).
    struct Session {
        using Clock = rtnp::Connection::Clock;

        Session(std::uint16_t id, std::uint32_t token, asio::ip::udp::endpoint from, std::uint64_t clientNonce,
            std::string playerName, Clock::time_point now) :
            clientId(id), endpoint(std::move(from)), nonce(clientNonce), name(std::move(playerName)),
            connection(token, now), malformedWindowStart(now), floodWindowStart(now)
        {}

        // Queues a message; reliable ones go through the send window.
        void send(rtnp::Message const &message) { connection.send(message, Clock::now()); }
        std::uint32_t token() const { return connection.sessionToken(); }

        std::uint16_t clientId;
        asio::ip::udp::endpoint endpoint;
        std::uint64_t nonce;
        std::string name;
        rtnp::SessionState state = rtnp::SessionState::Lobby;
        rtnp::Connection connection;
        std::uint16_t roomId = 0;

        // Abuse limits (section 8)
        Clock::time_point malformedWindowStart;
        int malformedCount = 0;
        Clock::time_point floodWindowStart;
        int packetCount = 0;
        int floodSeconds = 0;
    };
}

#endif /* !SESSION_HPP_ */
