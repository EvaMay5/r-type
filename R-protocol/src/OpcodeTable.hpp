/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** OpcodeTable
*/

#ifndef OPCODETABLE_HPP_
#define OPCODETABLE_HPP_

#include <cstddef>
#include <cstdint>
#include "Protocol.hpp"

namespace rtnp
{
    enum class Direction : std::uint8_t {
        ToServer = 1 << 0,
        ToClient = 1 << 1,
        Both = ToServer | ToClient,
    };

    constexpr std::uint8_t stateBit(SessionState s) { return static_cast<std::uint8_t>(1u << static_cast<unsigned>(s)); }

    // One row of the table in section 6.
    struct OpcodeInfo {
        Opcode opcode;
        const char *name;
        Direction direction;
        bool reliable;
        std::uint8_t states; // bitmask of stateBit(SessionState)
        std::size_t minPayload;
        std::size_t maxPayload;

        bool isHandshake() const { return states == stateBit(SessionState::Handshake); }
        bool allowedIn(SessionState s) const { return states & stateBit(s); }
        bool sentBy(Direction d) const
        {
            return static_cast<std::uint8_t>(direction) & static_cast<std::uint8_t>(d);
        }
        bool payloadSizeOk(std::size_t size) const { return size >= minPayload && size <= maxPayload; }
    };

    // nullptr for opcodes not listed in section 6 (0x00 included).
    const OpcodeInfo *findOpcode(std::uint8_t raw);
    OpcodeInfo const &opcodeInfo(Opcode opcode);
}

#endif /* !OPCODETABLE_HPP_ */
