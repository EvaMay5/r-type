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
#include <string>
#include <vector>

namespace rtype::net {
    constexpr std::uint16_t MAGIC = 0x5254;
    constexpr std::uint8_t VERSION = 7;
    constexpr std::uint16_t DEFAULT_PORT = 4242;
    constexpr unsigned int TICK_RATE = 60;
    constexpr std::size_t MAX_PLAYERS = 4;
    constexpr std::size_t MAX_CLIENTS = 16;
    constexpr float WORLD_WIDTH = 800.f;
    constexpr float WORLD_HEIGHT = 450.f;
    constexpr std::size_t MAX_PACKET = 1400;
    constexpr std::size_t MAX_SCENE_NAME = 255;
    constexpr std::uint8_t LEVEL_COUNT = 4;

    enum class PacketType : std::uint8_t
    {
        Connect = 1,
        Welcome = 2,
        Input = 3,
        Snapshot = 4,
        Disconnect = 5,
        ServerFull = 6,
        RoomListRequest = 7,
        RoomList = 8,
        RoomCreate = 9,
        RoomJoin = 10,
        RoomLeave = 11,
        Ready = 12,
        RoomState = 13,
        RoomError = 14,
        SelectLevel = 15,
    };

    enum class RoomPhase : std::uint8_t
    {
        Waiting = 0,
        InGame = 1,
    };

    enum class RoomErrorCode : std::uint8_t
    {
        RoomNotFound = 1,
        RoomFull = 2,
        GameInProgress = 3,
        TooManyRooms = 4,
        InvalidParams = 5,
    };

    enum InputFlags : std::uint8_t
    {
        Up = 1 << 0,
        Down = 1 << 1,
        Left = 1 << 2,
        Right = 1 << 3,
        Shoot = 1 << 4,
    };

    enum class EntityType : std::uint8_t
    {
        Player = 1,
        Enemy = 2,
        PlayerMissile = 3,
        EnemyMissile = 4,
        Boss = 5,
        BossMissile = 6,
        BioBoss = 7,
        BioBossFireball = 8,
        BioBossOrb = 9,
        BioBossSpinner = 10,
        Explosion = 11,
        BigExplosion = 12,
        Zigzag = 13,
        Seeker = 14,
        Walker = 15,
        Mine = 16,
        Hopper = 17,
        Gunship = 18,
        Rocket = 19,
        Plasma = 20,
        Warship = 21,
        WarshipPod = 22,
        ChargedMissile = 23,
        PowerUp = 24,
    };

    // EntityState::state of a Walker: walking or the aiming pose, facing left or right.
    enum WalkerState : std::uint8_t
    {
        WalkerWalkLeft = 0,
        WalkerWalkRight = 1,
        WalkerAimLeft = 2,
        WalkerAimRight = 3,
        WalkerAimDiagonalLeft = 4,
        WalkerAimDiagonalRight = 5,
        WalkerAimUpLeft = 6,
        WalkerAimUpRight = 7,
    };

    // EntityState::state of a Hopper: its pose, facing left or right.
    enum HopperState : std::uint8_t
    {
        HopperStandLeft = 0,
        HopperCrouchLeft = 1,
        HopperJumpLeft = 2,
        HopperStandRight = 3,
        HopperCrouchRight = 4,
        HopperJumpRight = 5,
    };

    // EntityState::state of a Mine.
    enum MineState : std::uint8_t
    {
        MineClosed = 0,
        MineArmed = 1,
    };

    // EntityState::state of a Rocket: its heading, in 16 steps of 22.5 degrees clockwise
    // from +x (0 right, 4 down, 8 left, 12 up).
    constexpr std::uint8_t ROCKET_DIRECTIONS = 16;

    enum WarshipState : std::uint8_t
    {
        WarshipCoreDim = 0,
        WarshipCoreLit = 1,
    };

    constexpr std::uint8_t WARSHIP_POD_DIRECTIONS = 5;

    // EntityState::state of a BioBoss: chest animation in the low bits, hit flag on top.
    enum BossState : std::uint8_t
    {
        BossClosed = 0,
        BossOpening = 1,
        BossOpen = 2,
        BossClosing = 3,
        BossAnimationMask = 0x0F,
        BossHurt = 1 << 7,
    };

    enum class PowerUpKind : std::uint8_t
    {
        ExtraShot = 0,
        Damage = 1,
        Speed = 2,
    };
    constexpr std::uint8_t POWER_UP_KINDS = 3;

    // EntityState::state of a Player (current charge) and a ChargedMissile (its level):
    // the charge level, 0 when not charging. See Charge.hpp.

    constexpr std::size_t HEADER_SIZE = 4;

    struct WelcomePacket
    {
        std::uint32_t clientId;
    };

    struct InputPacket
    {
        std::uint32_t sequence;
        std::uint8_t keys;
    };

    struct EntityState
    {
        std::uint32_t netId;
        EntityType type;
        float x;
        float y;
        std::uint8_t state = 0;  // type-specific, e.g. BossState
        std::uint8_t health = 0; // remaining life in percent, 0 without Life
    };

    constexpr std::size_t ENTITY_STATE_SIZE = 15;

    struct SnapshotPacket
    {
        std::uint32_t tick;
        std::uint32_t ackInput;
        float shipSpeed;
        std::vector<EntityState> entities;
    };
    constexpr std::size_t SNAPSHOT_FIXED_SIZE = HEADER_SIZE + 4 + 4 + 4 + 2;
    constexpr std::size_t MAX_SNAPSHOT_ENTITIES =
        (MAX_PACKET - SNAPSHOT_FIXED_SIZE) / ENTITY_STATE_SIZE;

    struct RoomInfo
    {
        std::uint16_t roomId;
        std::uint8_t players;
        std::uint8_t maxPlayers;
        RoomPhase phase;
    };

    constexpr std::size_t ROOM_INFO_SIZE = 5;

    struct RoomListPacket
    {
        std::vector<RoomInfo> rooms;
    };

    struct RoomCreatePacket
    {
        std::uint8_t maxPlayers;
    };

    struct RoomJoinPacket
    {
        std::uint16_t roomId;
    };

    struct ReadyPacket
    {
        bool ready;
    };

    struct SelectLevelPacket
    {
        std::uint8_t level;
    };

    struct RoomMember
    {
        std::uint32_t clientId;
        std::uint8_t slot;
        bool ready;
        std::uint32_t shipNetId;
    };

    constexpr std::size_t ROOM_MEMBER_SIZE = 10;

    struct RoomStatePacket
    {
        std::uint16_t roomId;
        std::uint32_t ownerClientId;
        std::uint8_t maxPlayers;
        RoomPhase phase;
        std::uint8_t level;
        std::vector<RoomMember> members;
        std::string scene;
    };

    struct RoomErrorPacket
    {
        RoomErrorCode code;
    };

    std::vector<std::uint8_t> encode(PacketType type);
    std::vector<std::uint8_t> encode(WelcomePacket const &packet);
    std::vector<std::uint8_t> encode(InputPacket const &packet);
    std::vector<std::uint8_t> encode(SnapshotPacket const &packet);
    std::vector<std::uint8_t> encode(RoomListPacket const &packet);
    std::vector<std::uint8_t> encode(RoomCreatePacket const &packet);
    std::vector<std::uint8_t> encode(RoomJoinPacket const &packet);
    std::vector<std::uint8_t> encode(ReadyPacket const &packet);
    std::vector<std::uint8_t> encode(SelectLevelPacket const &packet);
    std::vector<std::uint8_t> encode(RoomStatePacket const &packet);
    std::vector<std::uint8_t> encode(RoomErrorPacket const &packet);

    std::optional<PacketType> decodeType(std::span<const std::uint8_t> data);
    std::optional<WelcomePacket> decodeWelcome(std::span<const std::uint8_t> data);
    std::optional<InputPacket> decodeInput(std::span<const std::uint8_t> data);
    std::optional<SnapshotPacket> decodeSnapshot(std::span<const std::uint8_t> data);
    std::optional<RoomListPacket> decodeRoomList(std::span<const std::uint8_t> data);
    std::optional<RoomCreatePacket> decodeRoomCreate(std::span<const std::uint8_t> data);
    std::optional<RoomJoinPacket> decodeRoomJoin(std::span<const std::uint8_t> data);
    std::optional<ReadyPacket> decodeReady(std::span<const std::uint8_t> data);
    std::optional<SelectLevelPacket> decodeSelectLevel(std::span<const std::uint8_t> data);
    std::optional<RoomStatePacket> decodeRoomState(std::span<const std::uint8_t> data);
    std::optional<RoomErrorPacket> decodeRoomError(std::span<const std::uint8_t> data);
}

#endif /* !PROTOCOL_HPP_ */
