/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Header
*/

#ifndef HEADER_HPP_
#define HEADER_HPP_

#include <cstdint>
#include <span>
#include <vector>
#include "Protocol.hpp"

namespace rengine::net
{
    // The 19-byte header in front of every datagram (docs/protocol.md, section 3).
    struct PacketHeader {
        std::uint16_t magic = MAGIC;
        std::uint8_t version = VERSION;
        std::uint8_t msgId = 0;
        std::uint8_t flags = 0;
        std::uint32_t token = 0;
        std::uint16_t seq = 0;
        std::uint16_t ack = 0;
        std::uint32_t ackBits = 0;
        std::uint16_t relSeq = 0;

        bool isReliable() const { return flags & flags::RELIABLE; }
        bool hasAck() const { return flags & flags::ACK_VALID; }
    };

    enum class HeaderStatus {
        Ok,
        BadSize,    // shorter than a header or longer than MAX_DATAGRAM_SIZE
        BadMagic,
        BadVersion, // the header is still filled: a ConnectRequest gets a ConnectReject
        BadFlags,
    };

    // `header` is filled whenever the datagram holds at least HEADER_SIZE bytes.
    HeaderStatus readHeader(std::span<const std::uint8_t> datagram, PacketHeader &header);
    void writeHeader(std::vector<std::uint8_t> &out, PacketHeader const &header);
}

#endif /* !HEADER_HPP_ */
