/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** HandshakeGuard
*/

#include <algorithm>
#include <random>
#include <vector>
#include "HandshakeGuard.hpp"
#include "Codec.hpp"

rtype::HandshakeGuard::HandshakeGuard() : _epoch(Clock::now())
{
    std::random_device device;

    for (auto &byte : _secret)
        byte = static_cast<std::uint8_t>(device());
}

std::uint64_t rtype::HandshakeGuard::cookie(asio::ip::udp::endpoint const &from, std::uint64_t nonce,
    Clock::time_point now) const
{
    return cookieForWindow(from, nonce, windowAt(now));
}

bool rtype::HandshakeGuard::verify(asio::ip::udp::endpoint const &from, std::uint64_t nonce, std::uint64_t cookie,
    Clock::time_point now) const
{
    std::uint64_t const window = windowAt(now);

    return cookie == cookieForWindow(from, nonce, window)
        || (window > 0 && cookie == cookieForWindow(from, nonce, window - 1));
}

bool rtype::HandshakeGuard::allow(asio::ip::address const &address, Clock::time_point now)
{
    if (_buckets.size() >= MAX_TRACKED_ADDRESSES)
        forgetIdle(now);
    if (_buckets.size() >= MAX_TRACKED_ADDRESSES)
        return false; // still full: under attack from many addresses, refuse new ones

    auto [it, inserted] = _buckets.try_emplace(address.to_string(), Bucket{HANDSHAKES_PER_SECOND, now});
    Bucket &bucket = it->second;
    double const elapsed = std::chrono::duration<double>(now - bucket.last).count();
    bucket.tokens = std::min(HANDSHAKES_PER_SECOND, bucket.tokens + elapsed * HANDSHAKES_PER_SECOND);
    bucket.last = now;
    if (bucket.tokens < 1.0)
        return false;
    bucket.tokens -= 1.0;
    return true;
}

std::uint64_t rtype::HandshakeGuard::cookieForWindow(asio::ip::udp::endpoint const &from, std::uint64_t nonce,
    std::uint64_t window) const
{
    std::vector<std::uint8_t> data;
    rtnp::Writer w(data);

    if (from.address().is_v4()) {
        for (auto b : from.address().to_v4().to_bytes())
            w.u8(b);
    } else {
        for (auto b : from.address().to_v6().to_bytes())
            w.u8(b);
    }
    w.u16(from.port());
    w.u64(nonce);
    w.u64(window);
    return rtnp::sipHash24(_secret, data);
}

std::uint64_t rtype::HandshakeGuard::windowAt(Clock::time_point now) const
{
    return static_cast<std::uint64_t>((now - _epoch) / COOKIE_WINDOW);
}

void rtype::HandshakeGuard::forgetIdle(Clock::time_point now)
{
    // A bucket idle for a second is full again: same as not tracking it.
    std::erase_if(_buckets, [now](auto const &entry) { return now - entry.second.last >= std::chrono::seconds(1); });
}
