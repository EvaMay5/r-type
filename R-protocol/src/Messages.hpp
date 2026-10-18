/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Messages
*/

#ifndef MESSAGES_HPP_
#define MESSAGES_HPP_

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <variant>
#include <vector>
#include "Protocol.hpp"

// Message payloads of section 7, fields in wire order. Each struct knows its
// opcode; decode() and encode() convert between structs and payload bytes.
namespace rtnp
{
    // ---- 7.1 Connection ----
    struct ConnectRequest {
        static constexpr Opcode OPCODE = Opcode::ConnectRequest;
        std::uint64_t clientNonce = 0;
    };

    struct ConnectChallenge {
        static constexpr Opcode OPCODE = Opcode::ConnectChallenge;
        std::uint64_t clientNonce = 0;
        std::uint64_t cookie = 0;
    };

    struct ConnectResponse {
        static constexpr Opcode OPCODE = Opcode::ConnectResponse;
        std::uint64_t clientNonce = 0;
        std::uint64_t cookie = 0;
        std::string name;
    };

    struct ConnectAccept {
        static constexpr Opcode OPCODE = Opcode::ConnectAccept;
        std::uint64_t clientNonce = 0;
        std::uint32_t sessionToken = 0;
        std::uint16_t clientId = 0;
        std::uint8_t tickRate = TICK_RATE;
        std::uint8_t snapshotRate = SNAPSHOT_RATE;
    };

    struct ConnectReject {
        static constexpr Opcode OPCODE = Opcode::ConnectReject;
        std::uint64_t clientNonce = 0;
        Reason reason = Reason::Quit;
    };

    struct Disconnect {
        static constexpr Opcode OPCODE = Opcode::Disconnect;
        Reason reason = Reason::Quit;
    };

    struct Ping {
        static constexpr Opcode OPCODE = Opcode::Ping;
        std::uint32_t pingId = 0;
        std::uint32_t sendTimeMs = 0;
    };

    struct Pong {
        static constexpr Opcode OPCODE = Opcode::Pong;
        std::uint32_t pingId = 0;
        std::uint32_t sendTimeMs = 0;
    };

    struct Ack {
        static constexpr Opcode OPCODE = Opcode::Ack;
    };

    struct Error {
        static constexpr Opcode OPCODE = Opcode::Error;
        Reason code = Reason::Quit;
        std::uint8_t relatedOpcode = 0;
    };

    // ---- 7.2 Lobby ----
    struct RoomListRequest {
        static constexpr Opcode OPCODE = Opcode::RoomListRequest;
    };

    struct RoomInfo {
        std::uint16_t roomId = 0;
        std::string name;
        std::uint8_t players = 0;
        std::uint8_t maxPlayers = 0;
        RoomStatus state = RoomStatus::Waiting;
    };

    struct RoomList {
        static constexpr Opcode OPCODE = Opcode::RoomList;
        std::vector<RoomInfo> rooms; // 0..16
    };

    struct RoomCreate {
        static constexpr Opcode OPCODE = Opcode::RoomCreate;
        std::string name;
        std::uint8_t maxPlayers = MAX_ROOM_PLAYERS;
    };

    struct RoomJoin {
        static constexpr Opcode OPCODE = Opcode::RoomJoin;
        std::uint16_t roomId = 0;
    };

    struct RoomLeave {
        static constexpr Opcode OPCODE = Opcode::RoomLeave;
    };

    struct RoomMember {
        std::uint16_t clientId = 0;
        std::uint8_t slot = 0;
        bool ready = false;
        std::string name;
    };

    struct RoomState {
        static constexpr Opcode OPCODE = Opcode::RoomState;
        std::uint16_t roomId = 0;
        std::uint16_t ownerClientId = 0;
        std::uint8_t maxPlayers = 0;
        std::vector<RoomMember> members; // 1..4
    };

    struct PlayerReady {
        static constexpr Opcode OPCODE = Opcode::PlayerReady;
        bool ready = false;
    };

    struct GameStartSlot {
        std::uint8_t slot = 0;
        std::uint32_t shipEntityId = 0;
    };

    struct GameStart {
        static constexpr Opcode OPCODE = Opcode::GameStart;
        std::uint8_t levelId = 0;
        std::uint32_t rngSeed = 0;
        std::uint8_t yourSlot = 0;
        std::vector<GameStartSlot> players; // 1..4
    };

    struct GameLoaded {
        static constexpr Opcode OPCODE = Opcode::GameLoaded;
    };

    // ---- 7.3 In game ----
    struct InputFrame {
        std::uint32_t inputSeq = 0;
        std::uint8_t buttons = 0;
    };

    struct PlayerInput {
        static constexpr Opcode OPCODE = Opcode::PlayerInput;
        std::vector<InputFrame> inputs; // 1..8, newest first, seq decreasing by 1
    };

    struct EntityState {
        std::uint32_t entityId = 0;
        EntityType type = EntityType::PlayerShip; // may hold unknown values
        std::uint8_t variant = 0;
        std::uint8_t flags = 0;
        std::uint8_t hp = 0;
        std::int16_t x = 0;  // pos
        std::int16_t y = 0;  // pos
        std::int16_t vx = 0; // vel
        std::int16_t vy = 0; // vel
    };

    struct WorldSnapshot {
        static constexpr Opcode OPCODE = Opcode::WorldSnapshot;
        std::uint32_t serverTick = 0;
        std::uint32_t lastInputSeq = 0;
        std::uint8_t part = 0;
        std::uint8_t partCount = 1;
        std::vector<EntityState> entities; // 0..72
    };

    struct DestroyedEntity {
        std::uint32_t entityId = 0;
        DestroyReason reason = DestroyReason::Despawn;
    };

    struct EntityDestroy {
        static constexpr Opcode OPCODE = Opcode::EntityDestroy;
        std::vector<DestroyedEntity> entities; // 1..200
    };

    struct PlayerStatus {
        static constexpr Opcode OPCODE = Opcode::PlayerStatus;
        std::uint8_t slot = 0;
        PlayerState state = PlayerState::Alive;
        std::uint8_t lives = 0;
        std::uint32_t score = 0;
    };

    struct GameEvent {
        static constexpr Opcode OPCODE = Opcode::GameEvent;
        GameEventType event = GameEventType::WaveStart; // may hold unknown values
        std::uint32_t param = 0;
    };

    struct FinalScore {
        std::uint8_t slot = 0;
        std::uint32_t score = 0;
    };

    struct GameOver {
        static constexpr Opcode OPCODE = Opcode::GameOver;
        GameResult result = GameResult::Defeat;
        std::vector<FinalScore> scores; // 1..4
    };

    using Message = std::variant<
        ConnectRequest, ConnectChallenge, ConnectResponse, ConnectAccept, ConnectReject,
        Disconnect, Ping, Pong, Ack, Error,
        RoomListRequest, RoomList, RoomCreate, RoomJoin, RoomLeave, RoomState,
        PlayerReady, GameStart, GameLoaded,
        PlayerInput, WorldSnapshot, EntityDestroy, PlayerStatus, GameEvent, GameOver>;

    Opcode opcodeOf(Message const &message);

    // Parses a payload (validation step 8). Returns nullopt for anything
    // malformed: wrong size, out-of-range enum or bool, bad string, bad count,
    // trailing bytes. Never reads outside `payload` and never allocates more
    // than the per-opcode maximum.
    std::optional<Message> decode(Opcode opcode, std::span<const std::uint8_t> payload);

    // Appends the payload bytes of `message` to `out`.
    void encode(Message const &message, std::vector<std::uint8_t> &out);
}

#endif /* !MESSAGES_HPP_ */
