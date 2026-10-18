/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Protocol
*/

#ifndef PROTOCOL_HPP_
#define PROTOCOL_HPP_

#include <cstddef>
#include <cstdint>

// Constants of the R-Engine network protocol. See docs/protocol.md.
namespace rengine::net
{
    inline constexpr std::uint16_t MAGIC = 0x5245; // "RE"
    inline constexpr std::uint8_t VERSION = 1;
    inline constexpr std::size_t HEADER_SIZE = 19;
    // Stays under every common path MTU: no IP fragmentation.
    inline constexpr std::size_t MAX_DATAGRAM_SIZE = 1200;
    inline constexpr std::size_t MAX_PAYLOAD_SIZE = MAX_DATAGRAM_SIZE - HEADER_SIZE;
    inline constexpr std::size_t RECEIVE_BUFFER_SIZE = 1500;
    inline constexpr std::size_t MAX_NAME_LENGTH = 16;

    namespace flags {
        inline constexpr std::uint8_t RELIABLE = 0x01;
        // `ack` / `ack_bits` are meaningful (the sender received something).
        inline constexpr std::uint8_t ACK_VALID = 0x02;
        inline constexpr std::uint8_t MASK = RELIABLE | ACK_VALID;
    }

    // Message ids 0..31 are used by the engine; games use 32..255.
    namespace msg {
        inline constexpr std::uint8_t ConnectRequest = 0;
        inline constexpr std::uint8_t ConnectAccept = 1;
        inline constexpr std::uint8_t ConnectReject = 2;
        inline constexpr std::uint8_t Disconnect = 3;
        inline constexpr std::uint8_t Ping = 4;
        inline constexpr std::uint8_t Pong = 5;
        inline constexpr std::uint8_t Ack = 6;
        inline constexpr std::uint8_t Input = 7;
        inline constexpr std::uint8_t Spawn = 8;
        inline constexpr std::uint8_t Destroy = 9;
        inline constexpr std::uint8_t Snapshot = 10;
        inline constexpr std::uint8_t FIRST_USER_ID = 32;
    }
}

namespace rengine
{
    // Identifies a client on a server. 0 means "nobody" (or "the server" on a client).
    using PeerId = std::uint16_t;
    inline constexpr PeerId NO_PEER = 0;

    enum class DisconnectReason : std::uint8_t {
        Quit = 0,           // the peer left on purpose
        Timeout = 1,        // no packet for 5 s: crash, network loss...
        ServerFull = 2,
        WrongGame = 3,      // the client is for another game (EngineConfig::gameId)
        VersionMismatch = 4,
        InvalidName = 5,
        Kicked = 6,         // by the game
        Malformed = 7,      // too many invalid packets
        Flood = 8,          // too many packets per second
        ServerShutdown = 9,
        ConnectFailed = 10, // client side: no answer to the handshake
        Overflow = 11,      // too many reliable messages waiting
    };

    const char *toString(DisconnectReason reason);
}

#endif /* !PROTOCOL_HPP_ */
