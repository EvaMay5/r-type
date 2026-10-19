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

namespace rtype::net
{
    constexpr std::uint16_t MAGIC = 0x5254; // "RT"
    constexpr std::uint8_t VERSION = 2;
    constexpr std::uint16_t DEFAULT_PORT = 4242;
    constexpr unsigned int TICK_RATE = 60;
    constexpr std::size_t MAX_PLAYERS = 4;
    constexpr std::size_t MAX_PACKET = 1400;

    enum class PacketType : std::uint8_t {
        Connect = 1,
        Welcome = 2,
        Input = 3,
        Snapshot = 4,
        Disconnect = 5,
        ServerFull = 6,
    };

    enum InputFlags : std::uint8_t {
        Up = 1 << 0,
        Down = 1 << 1,
        Left = 1 << 2,
        Right = 1 << 3,
        Shoot = 1 << 4,
    };

    enum class EntityType : std::uint8_t {
        Player = 1,
        Enemy = 2,
        PlayerMissile = 3,
    };

    constexpr std::size_t HEADER_SIZE = 4;

    struct WelcomePacket {
        std::uint32_t playerNetId;
    };

    struct InputPacket {
        std::uint32_t sequence;
        std::uint8_t keys;
    };

    struct EntityState {
        std::uint32_t netId;
        EntityType type;
        float x;
        float y;
    };

    constexpr std::size_t ENTITY_STATE_SIZE = 13;

    struct SnapshotPacket {
        std::uint32_t tick;
        std::uint32_t ackInput; // last Input sequence applied for the client receiving it
        std::vector<EntityState> entities;
    };
    constexpr std::size_t SNAPSHOT_FIXED_SIZE = HEADER_SIZE + 4 + 4 + 2;
    constexpr std::size_t MAX_SNAPSHOT_ENTITIES = (MAX_PACKET - SNAPSHOT_FIXED_SIZE) / ENTITY_STATE_SIZE;

    std::vector<std::uint8_t> encode(PacketType type);
    std::vector<std::uint8_t> encode(WelcomePacket const &packet);
    std::vector<std::uint8_t> encode(InputPacket const &packet);
    std::vector<std::uint8_t> encode(SnapshotPacket const &packet);

    std::optional<PacketType> decodeType(std::span<const std::uint8_t> data);
    std::optional<WelcomePacket> decodeWelcome(std::span<const std::uint8_t> data);
    std::optional<InputPacket> decodeInput(std::span<const std::uint8_t> data);
    std::optional<SnapshotPacket> decodeSnapshot(std::span<const std::uint8_t> data);
}

#endif /* !PROTOCOL_HPP_ */
