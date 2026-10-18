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

namespace rtnp
{
    // The 22-byte packet header (section 3).
    struct Header {
        std::uint16_t magic = MAGIC;
        std::uint8_t version = VERSION;
        std::uint8_t opcode = 0;
        std::uint16_t payloadSize = 0;
        std::uint8_t flags = 0;
        std::uint8_t reserved = 0;
        std::uint32_t sessionToken = 0;
        std::uint16_t seq = 0;
        std::uint16_t ack = 0;
        std::uint32_t ackBits = 0;
        std::uint16_t relSeq = 0;

        bool isReliable() const { return flags & FLAG_RELIABLE; }
    };

    enum class HeaderStatus {
        Ok,
        BadSize,         // datagram shorter than a header or longer than 1200 bytes
        BadMagic,
        VersionMismatch, // everything else may still be valid (see 7.1)
        BadFlags,        // unknown flag bits or reserved byte set
        BadLength,       // payload_size != datagram size - 22
    };

    // Validation steps 1-3 of section 8. `header` is filled whenever at
    // least HEADER_SIZE bytes were given, even if a check fails.
    HeaderStatus parseHeader(std::span<const std::uint8_t> datagram, Header &header);

    void writeHeader(std::vector<std::uint8_t> &out, Header const &header);
}

#endif /* !HEADER_HPP_ */
