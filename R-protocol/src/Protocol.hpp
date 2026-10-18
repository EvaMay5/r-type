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

// Constants and enums of the R-Type Network Protocol (RTNP v1).
// Section numbers refer to R-Type-Network-Protocol-RTNP.md.
namespace rtnp
{
    // ---- Encoding and header (sections 2, 3) ----
    inline constexpr std::uint16_t MAGIC = 0x5254;
    inline constexpr std::uint8_t VERSION = 1;
    inline constexpr std::size_t HEADER_SIZE = 22;
    inline constexpr std::size_t MAX_DATAGRAM_SIZE = 1200;
    inline constexpr std::size_t MAX_PAYLOAD_SIZE = MAX_DATAGRAM_SIZE - HEADER_SIZE;
    inline constexpr std::size_t RECEIVE_BUFFER_SIZE = 1500;
    inline constexpr std::uint8_t FLAG_RELIABLE = 0x01;

    inline constexpr std::size_t MAX_PLAYER_NAME = 16;
    inline constexpr std::size_t MAX_ROOM_NAME = 24;

    inline constexpr float PLAYFIELD_WIDTH = 1920.f;
    inline constexpr float PLAYFIELD_HEIGHT = 1080.f;

    // ---- Timing (sections 4, 5) ----
    inline constexpr std::uint8_t TICK_RATE = 60;
    inline constexpr std::uint8_t SNAPSHOT_RATE = 30;

    // ---- Server limits (sections 7.2, 8) ----
    inline constexpr std::size_t MAX_SESSIONS = 64;
    inline constexpr std::size_t MAX_ROOMS = 16;
    inline constexpr std::uint8_t MAX_ROOM_PLAYERS = 4;

    // ---- In-game limits (section 7.3) ----
    inline constexpr std::size_t INPUT_HISTORY = 8;
    inline constexpr std::uint32_t MAX_INPUT_AHEAD = 120;
    inline constexpr std::size_t SNAPSHOT_ENTITIES_PER_PART = 72;
    inline constexpr std::size_t SNAPSHOT_MAX_PARTS = 8;
    inline constexpr std::size_t SNAPSHOT_MAX_ENTITIES = SNAPSHOT_ENTITIES_PER_PART * SNAPSHOT_MAX_PARTS;
    inline constexpr std::size_t SNAPSHOT_ENTITY_SIZE = 16;
    inline constexpr std::size_t MAX_DESTROY_PER_MESSAGE = 200;

    enum class Opcode : std::uint8_t {
        ConnectRequest = 0x01,
        ConnectChallenge = 0x02,
        ConnectResponse = 0x03,
        ConnectAccept = 0x04,
        ConnectReject = 0x05,
        Disconnect = 0x06,
        Ping = 0x07,
        Pong = 0x08,
        Ack = 0x09,
        Error = 0x0A,
        RoomListRequest = 0x10,
        RoomList = 0x11,
        RoomCreate = 0x12,
        RoomJoin = 0x13,
        RoomLeave = 0x14,
        RoomState = 0x15,
        PlayerReady = 0x16,
        GameStart = 0x17,
        GameLoaded = 0x18,
        PlayerInput = 0x20,
        WorldSnapshot = 0x21,
        EntityDestroy = 0x22,
        PlayerStatus = 0x23,
        GameEvent = 0x24,
        GameOver = 0x25,
    };

    // Shared by CONNECT_REJECT, DISCONNECT and ERROR. Any u8 may arrive on
    // the wire: unknown values are kept as-is and shown as "unknown error".
    enum class Reason : std::uint8_t {
        Quit = 0,
        VersionMismatch = 1,
        ServerFull = 2,
        InvalidName = 3,
        Timeout = 4,
        KickedMalformed = 5,
        KickedFlood = 6,
        ServerShutdown = 7,
        RoomNotFound = 16,
        RoomFull = 17,
        GameInProgress = 18,
        InvalidRoomParams = 19,
        TooManyRooms = 20,
    };

    const char *reasonToString(Reason reason);

    enum class SessionState : std::uint8_t {
        Handshake,
        Lobby,
        Room,
        Loading,
        InGame,
    };

    namespace Buttons
    {
        inline constexpr std::uint8_t UP = 1 << 0;
        inline constexpr std::uint8_t DOWN = 1 << 1;
        inline constexpr std::uint8_t LEFT = 1 << 2;
        inline constexpr std::uint8_t RIGHT = 1 << 3;
        inline constexpr std::uint8_t FIRE = 1 << 4;
        inline constexpr std::uint8_t FORCE = 1 << 5;
        inline constexpr std::uint8_t MASK = 0x3F; // bits 6-7 are reserved
    }

    enum class EntityType : std::uint8_t {
        PlayerShip = 0,
        ForcePod = 1,
        PlayerShot = 2,
        ChargedBeam = 3,
        Flyer = 16,
        Walker = 17,
        Turret = 18,
        SnakeSegment = 19,
        EnemyShot = 32,
        PowerUp = 48,
        Obstacle = 64,
        Boss = 96,
        BossPart = 97,
    };

    namespace EntityFlags
    {
        inline constexpr std::uint8_t INVULNERABLE = 1 << 0;
        inline constexpr std::uint8_t CHARGING = 1 << 1;
        inline constexpr std::uint8_t HIT_FLASH = 1 << 2;
    }

    enum class RoomStatus : std::uint8_t { Waiting = 0, InGame = 1 };
    enum class DestroyReason : std::uint8_t { Despawn = 0, Killed = 1, Collected = 2 };
    enum class PlayerState : std::uint8_t { Alive = 0, Dead = 1, Respawning = 2, Out = 3 };
    enum class GameEventType : std::uint8_t { WaveStart = 0, BossIncoming = 1, LevelClear = 2, PlayerLeft = 3 };
    enum class GameResult : std::uint8_t { Defeat = 0, Victory = 1, Aborted = 2 };
}

#endif /* !PROTOCOL_HPP_ */
