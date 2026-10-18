/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Protocol
*/

#ifndef PROTOCOL_HPP_
    #define PROTOCOL_HPP_

#include <cstdint>
#include <optional>
#include <span>
#include <vector>
#include "NetworkManager.hpp"
#include "Serializer.hpp"

// R-Type network protocol, over UDP. Full description: docs/protocol.md.
//
// The server is authoritative: clients only send their inputs, the server
// runs the game and sends back a snapshot of every entity each tick. Nothing
// is resent: a lost snapshot is replaced by the next one, and a lost input is
// replaced by the next one (shots are a counter, so none are missed).
//
// Clients draw the world INTERPOLATION_DELAY_MS in the past, between two
// snapshots they already have, so they never guess ahead of the server.
namespace rtype::protocol
{
    constexpr std::uint16_t MAGIC = 0x5254; // "RT"
    constexpr std::uint8_t VERSION = 2;
    constexpr std::uint16_t DEFAULT_PORT = 4242;
    constexpr std::uint8_t MAX_PLAYERS = 4;

    constexpr float HELLO_INTERVAL = 0.5f;
    constexpr float TIMEOUT = 3.f;
    constexpr double INTERPOLATION_DELAY_MS = 50.;

    enum class MsgType : std::uint8_t {
        // Client -> Server
        Hello = 0x01,
        Input = 0x02,
        Bye = 0x03,
        // Server -> Client
        Welcome = 0x10,
        Reject = 0x11,
        Snapshot = 0x12,
    };

    enum class RejectReason : std::uint8_t {
        ServerFull = 1,
        VersionMismatch = 2,
    };

    enum class EntityKind : std::uint8_t {
        Player = 1,
        Missile = 2,
        Enemy = 3,
    };

    namespace Button
    {
        constexpr std::uint8_t Up = 1 << 0;
        constexpr std::uint8_t Down = 1 << 1;
        constexpr std::uint8_t Left = 1 << 2;
        constexpr std::uint8_t Right = 1 << 3;
    }

    struct Header {
        std::uint8_t version;
        MsgType type;
    };

    struct InputMsg {
        std::uint32_t seq;      // increases with every Input, older ones are dropped
        std::uint8_t buttons;   // Button bits held down
        std::uint8_t shots;     // shots fired since connecting, wraps at 256
    };

    struct WelcomeMsg {
        std::uint8_t playerId;  // 1..MAX_PLAYERS
    };

    struct RejectMsg {
        RejectReason reason;
    };

    struct EntityState {
        std::uint32_t netId;    // unique for the whole game, never reused
        EntityKind kind;
        std::uint8_t owner;     // playerId for players and their missiles, 0 otherwise
        float x;
        float y;
        float vx;
        float vy;
    };

    // A snapshot too big for one datagram is split into parts that share the
    // same tick. Only a complete set of parts tells what entities are gone.
    struct SnapshotMsg {
        std::uint32_t tick;
        std::uint32_t time;     // ms since the server started, for interpolation
        std::uint8_t part;
        std::uint8_t partCount;
        std::vector<EntityState> entities;
    };

    constexpr std::size_t HEADER_SIZE = 4;
    constexpr std::size_t SNAPSHOT_HEADER_SIZE = 11;
    constexpr std::size_t ENTITY_STATE_SIZE = 22;
    constexpr std::size_t MAX_ENTITIES_PER_PART =
        (MAX_PACKET_SIZE - HEADER_SIZE - SNAPSHOT_HEADER_SIZE) / ENTITY_STATE_SIZE;

    rengine::PacketWriter encodeHello();
    rengine::PacketWriter encodeBye();
    rengine::PacketWriter encode(InputMsg const &msg);
    rengine::PacketWriter encode(WelcomeMsg const &msg);
    rengine::PacketWriter encode(RejectMsg const &msg);
    std::vector<rengine::PacketWriter> encodeSnapshot(std::uint32_t tick, std::uint32_t time, std::span<const EntityState> entities);

    // Checks the magic number only: the caller decides what to do with
    // another version (the server answers it with a Reject).
    std::optional<Header> decodeHeader(rengine::PacketReader &reader);
    std::optional<InputMsg> decodeInput(rengine::PacketReader &reader);
    std::optional<WelcomeMsg> decodeWelcome(rengine::PacketReader &reader);
    std::optional<RejectMsg> decodeReject(rengine::PacketReader &reader);
    std::optional<SnapshotMsg> decodeSnapshot(rengine::PacketReader &reader);
}

#endif /* !PROTOCOL_HPP_ */
