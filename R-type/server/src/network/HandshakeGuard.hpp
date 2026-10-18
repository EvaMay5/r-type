/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** HandshakeGuard
*/

#ifndef HANDSHAKEGUARD_HPP_
#define HANDSHAKEGUARD_HPP_

#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <asio.hpp>
#include "SipHash.hpp"

namespace rtype
{
    // Stateless handshake cookie and per-IP rate limit (sections 5 and 8).
    // The server stores nothing per client until the cookie comes back.
    class HandshakeGuard
    {
    public:
        using Clock = std::chrono::steady_clock;

        static constexpr std::chrono::seconds COOKIE_WINDOW{10};
        static constexpr double HANDSHAKES_PER_SECOND = 10.0;
        static constexpr std::size_t MAX_TRACKED_ADDRESSES = 4096;

        HandshakeGuard();

        // cookie = SipHash(secret, ip, port, nonce, time / 10 s)
        std::uint64_t cookie(asio::ip::udp::endpoint const &from, std::uint64_t nonce, Clock::time_point now) const;
        // Accepts the cookie of the current and of the previous window.
        bool verify(asio::ip::udp::endpoint const &from, std::uint64_t nonce, std::uint64_t cookie,
            Clock::time_point now) const;
        // Token bucket per source IP; false = drop the packet.
        bool allow(asio::ip::address const &address, Clock::time_point now);

    private:
        struct Bucket {
            double tokens;
            Clock::time_point last;
        };

        rtnp::SipKey _secret{};
        Clock::time_point _epoch;
        std::unordered_map<std::string, Bucket> _buckets;

        std::uint64_t cookieForWindow(asio::ip::udp::endpoint const &from, std::uint64_t nonce, std::uint64_t window) const;
        std::uint64_t windowAt(Clock::time_point now) const;
        void forgetIdle(Clock::time_point now);
    };
}

#endif /* !HANDSHAKEGUARD_HPP_ */
