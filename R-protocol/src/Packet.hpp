/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Packet
*/

#ifndef PACKET_HPP_
#define PACKET_HPP_

#include <cstdint>
#include <span>
#include <vector>
#include "Header.hpp"
#include "Messages.hpp"
#include "OpcodeTable.hpp"

namespace rtnp
{
    enum class PacketError {
        None,
        BadSize,
        BadHeader,
        VersionMismatch,
        UnknownOpcode,
        WrongDirection,
        BadReliableFlag, // RELIABLE flag does not match the opcode
    };

    // A datagram whose header passed validation steps 1-4 of section 8.
    struct RawPacket {
        Header header;
        const OpcodeInfo *info = nullptr;
        std::span<const std::uint8_t> payload;
    };

    // Steps 1-4: size, header constants, length, opcode and direction.
    // `sender` is the side that is supposed to have sent the datagram.
    // Session (5), state (6), payload (7-8, see decode()) and semantics (9)
    // are checked by the caller.
    PacketError readPacket(std::span<const std::uint8_t> datagram, Direction sender, RawPacket &out);

    // Serializes header + payload. Fills opcode, payloadSize and the RELIABLE
    // flag from the message; the caller sets token, seq, ack, ackBits, relSeq.
    std::vector<std::uint8_t> encodePacket(Header header, Message const &message);

    // A packet outside any Connection (handshake, version mismatch reject):
    // seq, ack and ack_bits are 0.
    std::vector<std::uint8_t> encodeStandalone(Message const &message, std::uint32_t token = 0, std::uint8_t version = VERSION);
}

#endif /* !PACKET_HPP_ */
