/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetAddress
*/

#ifndef NETADDRESS_HPP_
#define NETADDRESS_HPP_

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace rengine::net
{
    // IPv4 address and port, as a plain value: no Asio type leaks out of the transport.
    struct NetAddress {
        std::uint32_t ip = 0;
        std::uint16_t port = 0;

        bool operator==(NetAddress const &) const = default;

        std::string toString() const
        {
            return std::to_string(ip >> 24) + "." + std::to_string((ip >> 16) & 0xFF) + "."
                + std::to_string((ip >> 8) & 0xFF) + "." + std::to_string(ip & 0xFF) + ":" + std::to_string(port);
        }
    };
}

template <>
struct std::hash<rengine::net::NetAddress> {
    std::size_t operator()(rengine::net::NetAddress const &a) const noexcept
    {
        return std::hash<std::uint64_t>{}((static_cast<std::uint64_t>(a.ip) << 16) | a.port);
    }
};

#endif /* !NETADDRESS_HPP_ */
