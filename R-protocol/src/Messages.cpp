/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Messages
*/

#include "Messages.hpp"
#include "Codec.hpp"
#include "OpcodeTable.hpp"

namespace rtnp
{
    namespace
    {
        constexpr std::size_t HANDSHAKE_PADDED_SIZE = 64;
        constexpr std::uint8_t MAX_SLOT = MAX_ROOM_PLAYERS - 1;

        template <typename Enum>
        bool readEnum(Reader &r, Enum &out, std::uint8_t max)
        {
            std::uint8_t raw = 0;

            if (!r.u8(raw) || raw > max)
                return false;
            out = static_cast<Enum>(raw);
            return true;
        }

        // Enums whose unknown values must be tolerated (codes, event types, entity types).
        template <typename Enum>
        bool readOpenEnum(Reader &r, Enum &out)
        {
            std::uint8_t raw = 0;

            if (!r.u8(raw))
                return false;
            out = static_cast<Enum>(raw);
            return true;
        }

        template <typename Enum>
        void writeEnum(Writer &w, Enum value)
        {
            w.u8(static_cast<std::uint8_t>(value));
        }

        // Checks a count against its bounds and against the bytes left, before any loop.
        bool countFits(Reader const &r, std::size_t count, std::size_t min, std::size_t max, std::size_t minEntrySize)
        {
            return count >= min && count <= max && count * minEntrySize <= r.remaining();
        }

        // ---- 7.1 Connection ----

        bool parse(Reader &r, ConnectRequest &m)
        {
            return r.u64(m.clientNonce) && r.skip(r.remaining());
        }
        void write(Writer &w, ConnectRequest const &m)
        {
            w.u64(m.clientNonce);
            w.zeros(HANDSHAKE_PADDED_SIZE - 8);
        }

        bool parse(Reader &r, ConnectChallenge &m) { return r.u64(m.clientNonce) && r.u64(m.cookie); }
        void write(Writer &w, ConnectChallenge const &m)
        {
            w.u64(m.clientNonce);
            w.u64(m.cookie);
        }

        bool parse(Reader &r, ConnectResponse &m)
        {
            return r.u64(m.clientNonce) && r.u64(m.cookie) && r.str(m.name, MAX_PLAYER_NAME) && r.skip(r.remaining());
        }
        void write(Writer &w, ConnectResponse const &m)
        {
            std::size_t const start = w.size();

            w.u64(m.clientNonce);
            w.u64(m.cookie);
            w.str(m.name);
            w.zeros(HANDSHAKE_PADDED_SIZE - (w.size() - start));
        }

        bool parse(Reader &r, ConnectAccept &m)
        {
            return r.u64(m.clientNonce) && r.u32(m.sessionToken) && r.u16(m.clientId) && r.u8(m.tickRate)
                && r.u8(m.snapshotRate) && m.sessionToken != 0;
        }
        void write(Writer &w, ConnectAccept const &m)
        {
            w.u64(m.clientNonce);
            w.u32(m.sessionToken);
            w.u16(m.clientId);
            w.u8(m.tickRate);
            w.u8(m.snapshotRate);
        }

        bool parse(Reader &r, ConnectReject &m) { return r.u64(m.clientNonce) && readOpenEnum(r, m.reason); }
        void write(Writer &w, ConnectReject const &m)
        {
            w.u64(m.clientNonce);
            writeEnum(w, m.reason);
        }

        bool parse(Reader &r, Disconnect &m) { return readOpenEnum(r, m.reason); }
        void write(Writer &w, Disconnect const &m) { writeEnum(w, m.reason); }

        bool parse(Reader &r, Ping &m) { return r.u32(m.pingId) && r.u32(m.sendTimeMs); }
        void write(Writer &w, Ping const &m)
        {
            w.u32(m.pingId);
            w.u32(m.sendTimeMs);
        }

        bool parse(Reader &r, Pong &m) { return r.u32(m.pingId) && r.u32(m.sendTimeMs); }
        void write(Writer &w, Pong const &m)
        {
            w.u32(m.pingId);
            w.u32(m.sendTimeMs);
        }

        bool parse(Reader &, Ack &) { return true; }
        void write(Writer &, Ack const &) {}

        bool parse(Reader &r, Error &m) { return readOpenEnum(r, m.code) && r.u8(m.relatedOpcode); }
        void write(Writer &w, Error const &m)
        {
            writeEnum(w, m.code);
            w.u8(m.relatedOpcode);
        }

        // ---- 7.2 Lobby ----

        bool parse(Reader &, RoomListRequest &) { return true; }
        void write(Writer &, RoomListRequest const &) {}

        bool parse(Reader &r, RoomList &m)
        {
            constexpr std::size_t MIN_ENTRY = 2 + 2 + 1 + 1 + 1; // name of 1 byte
            std::uint8_t count = 0;

            if (!r.u8(count) || !countFits(r, count, 0, MAX_ROOMS, MIN_ENTRY))
                return false;
            m.rooms.resize(count);
            for (auto &room : m.rooms) {
                if (!r.u16(room.roomId) || !r.str(room.name, MAX_ROOM_NAME) || !r.u8(room.players)
                    || !r.u8(room.maxPlayers) || !readEnum(r, room.state, 1))
                    return false;
                if (room.roomId == 0 || room.maxPlayers == 0 || room.maxPlayers > MAX_ROOM_PLAYERS
                    || room.players > room.maxPlayers)
                    return false;
            }
            return true;
        }
        void write(Writer &w, RoomList const &m)
        {
            w.u8(static_cast<std::uint8_t>(m.rooms.size()));
            for (auto const &room : m.rooms) {
                w.u16(room.roomId);
                w.str(room.name);
                w.u8(room.players);
                w.u8(room.maxPlayers);
                writeEnum(w, room.state);
            }
        }

        // max_players is range-checked by the server, which answers INVALID_ROOM_PARAMS.
        bool parse(Reader &r, RoomCreate &m) { return r.str(m.name, MAX_ROOM_NAME) && r.u8(m.maxPlayers); }
        void write(Writer &w, RoomCreate const &m)
        {
            w.str(m.name);
            w.u8(m.maxPlayers);
        }

        bool parse(Reader &r, RoomJoin &m) { return r.u16(m.roomId) && m.roomId != 0; }
        void write(Writer &w, RoomJoin const &m) { w.u16(m.roomId); }

        bool parse(Reader &, RoomLeave &) { return true; }
        void write(Writer &, RoomLeave const &) {}

        bool parse(Reader &r, RoomState &m)
        {
            constexpr std::size_t MIN_ENTRY = 2 + 1 + 1 + 2;
            std::uint8_t count = 0;

            if (!r.u16(m.roomId) || !r.u16(m.ownerClientId) || !r.u8(m.maxPlayers) || !r.u8(count))
                return false;
            if (m.roomId == 0 || m.maxPlayers == 0 || m.maxPlayers > MAX_ROOM_PLAYERS || count > m.maxPlayers
                || !countFits(r, count, 1, MAX_ROOM_PLAYERS, MIN_ENTRY))
                return false;
            m.members.resize(count);
            for (auto &member : m.members) {
                if (!r.u16(member.clientId) || !r.u8(member.slot) || !r.boolean(member.ready)
                    || !r.str(member.name, MAX_PLAYER_NAME) || member.slot > MAX_SLOT)
                    return false;
            }
            return true;
        }
        void write(Writer &w, RoomState const &m)
        {
            w.u16(m.roomId);
            w.u16(m.ownerClientId);
            w.u8(m.maxPlayers);
            w.u8(static_cast<std::uint8_t>(m.members.size()));
            for (auto const &member : m.members) {
                w.u16(member.clientId);
                w.u8(member.slot);
                w.boolean(member.ready);
                w.str(member.name);
            }
        }

        bool parse(Reader &r, PlayerReady &m) { return r.boolean(m.ready); }
        void write(Writer &w, PlayerReady const &m) { w.boolean(m.ready); }

        bool parse(Reader &r, GameStart &m)
        {
            constexpr std::size_t ENTRY = 1 + 4;
            std::uint8_t count = 0;

            if (!r.u8(m.levelId) || !r.u32(m.rngSeed) || !r.u8(m.yourSlot) || !r.u8(count))
                return false;
            if (m.yourSlot > MAX_SLOT || !countFits(r, count, 1, MAX_ROOM_PLAYERS, ENTRY) || r.remaining() != count * ENTRY)
                return false;
            m.players.resize(count);
            for (auto &player : m.players) {
                if (!r.u8(player.slot) || !r.u32(player.shipEntityId) || player.slot > MAX_SLOT)
                    return false;
            }
            return true;
        }
        void write(Writer &w, GameStart const &m)
        {
            w.u8(m.levelId);
            w.u32(m.rngSeed);
            w.u8(m.yourSlot);
            w.u8(static_cast<std::uint8_t>(m.players.size()));
            for (auto const &player : m.players) {
                w.u8(player.slot);
                w.u32(player.shipEntityId);
            }
        }

        bool parse(Reader &, GameLoaded &) { return true; }
        void write(Writer &, GameLoaded const &) {}

        // ---- 7.3 In game ----

        bool parse(Reader &r, PlayerInput &m)
        {
            constexpr std::size_t ENTRY = 4 + 1;
            std::uint8_t count = 0;

            if (!r.u8(count) || !countFits(r, count, 1, INPUT_HISTORY, ENTRY) || r.remaining() != count * ENTRY)
                return false;
            m.inputs.resize(count);
            for (std::size_t i = 0; i < count; ++i) {
                auto &input = m.inputs[i];
                if (!r.u32(input.inputSeq) || !r.u8(input.buttons))
                    return false;
                input.buttons &= Buttons::MASK;
                if (i > 0 && input.inputSeq != m.inputs[i - 1].inputSeq - 1)
                    return false;
            }
            return true;
        }
        void write(Writer &w, PlayerInput const &m)
        {
            w.u8(static_cast<std::uint8_t>(m.inputs.size()));
            for (auto const &input : m.inputs) {
                w.u32(input.inputSeq);
                w.u8(input.buttons);
            }
        }

        bool parse(Reader &r, WorldSnapshot &m)
        {
            std::uint16_t count = 0;

            if (!r.u32(m.serverTick) || !r.u32(m.lastInputSeq) || !r.u8(m.part) || !r.u8(m.partCount) || !r.u16(count))
                return false;
            if (m.partCount == 0 || m.partCount > SNAPSHOT_MAX_PARTS || m.part >= m.partCount)
                return false;
            if (count > SNAPSHOT_ENTITIES_PER_PART || r.remaining() != count * SNAPSHOT_ENTITY_SIZE)
                return false;
            m.entities.resize(count);
            for (auto &e : m.entities) {
                if (!r.u32(e.entityId) || !readOpenEnum(r, e.type) || !r.u8(e.variant) || !r.u8(e.flags)
                    || !r.u8(e.hp) || !r.i16(e.x) || !r.i16(e.y) || !r.i16(e.vx) || !r.i16(e.vy))
                    return false;
            }
            return true;
        }
        void write(Writer &w, WorldSnapshot const &m)
        {
            w.u32(m.serverTick);
            w.u32(m.lastInputSeq);
            w.u8(m.part);
            w.u8(m.partCount);
            w.u16(static_cast<std::uint16_t>(m.entities.size()));
            for (auto const &e : m.entities) {
                w.u32(e.entityId);
                writeEnum(w, e.type);
                w.u8(e.variant);
                w.u8(e.flags);
                w.u8(e.hp);
                w.i16(e.x);
                w.i16(e.y);
                w.i16(e.vx);
                w.i16(e.vy);
            }
        }

        bool parse(Reader &r, EntityDestroy &m)
        {
            constexpr std::size_t ENTRY = 4 + 1;
            std::uint8_t count = 0;

            if (!r.u8(count) || !countFits(r, count, 1, MAX_DESTROY_PER_MESSAGE, ENTRY) || r.remaining() != count * ENTRY)
                return false;
            m.entities.resize(count);
            for (auto &e : m.entities) {
                if (!r.u32(e.entityId) || !readEnum(r, e.reason, 2))
                    return false;
            }
            return true;
        }
        void write(Writer &w, EntityDestroy const &m)
        {
            w.u8(static_cast<std::uint8_t>(m.entities.size()));
            for (auto const &e : m.entities) {
                w.u32(e.entityId);
                writeEnum(w, e.reason);
            }
        }

        bool parse(Reader &r, PlayerStatus &m)
        {
            return r.u8(m.slot) && m.slot <= MAX_SLOT && readEnum(r, m.state, 3) && r.u8(m.lives) && r.u32(m.score);
        }
        void write(Writer &w, PlayerStatus const &m)
        {
            w.u8(m.slot);
            writeEnum(w, m.state);
            w.u8(m.lives);
            w.u32(m.score);
        }

        bool parse(Reader &r, GameEvent &m) { return readOpenEnum(r, m.event) && r.u32(m.param); }
        void write(Writer &w, GameEvent const &m)
        {
            writeEnum(w, m.event);
            w.u32(m.param);
        }

        bool parse(Reader &r, GameOver &m)
        {
            constexpr std::size_t ENTRY = 1 + 4;
            std::uint8_t count = 0;

            if (!readEnum(r, m.result, 2) || !r.u8(count) || !countFits(r, count, 1, MAX_ROOM_PLAYERS, ENTRY)
                || r.remaining() != count * ENTRY)
                return false;
            m.scores.resize(count);
            for (auto &s : m.scores) {
                if (!r.u8(s.slot) || !r.u32(s.score) || s.slot > MAX_SLOT)
                    return false;
            }
            return true;
        }
        void write(Writer &w, GameOver const &m)
        {
            writeEnum(w, m.result);
            w.u8(static_cast<std::uint8_t>(m.scores.size()));
            for (auto const &s : m.scores) {
                w.u8(s.slot);
                w.u32(s.score);
            }
        }

        template <typename T>
        std::optional<Message> decodeAs(std::span<const std::uint8_t> payload)
        {
            Reader r(payload);
            T message{};

            if (!parse(r, message) || !r.done())
                return std::nullopt;
            return Message{std::move(message)};
        }
    }
}

rtnp::Opcode rtnp::opcodeOf(Message const &message)
{
    return std::visit([](auto const &m) { return std::decay_t<decltype(m)>::OPCODE; }, message);
}

std::optional<rtnp::Message> rtnp::decode(Opcode opcode, std::span<const std::uint8_t> payload)
{
    const OpcodeInfo *info = findOpcode(static_cast<std::uint8_t>(opcode));

    if (!info || !info->payloadSizeOk(payload.size()))
        return std::nullopt;
    switch (opcode) {
        case Opcode::ConnectRequest: return decodeAs<ConnectRequest>(payload);
        case Opcode::ConnectChallenge: return decodeAs<ConnectChallenge>(payload);
        case Opcode::ConnectResponse: return decodeAs<ConnectResponse>(payload);
        case Opcode::ConnectAccept: return decodeAs<ConnectAccept>(payload);
        case Opcode::ConnectReject: return decodeAs<ConnectReject>(payload);
        case Opcode::Disconnect: return decodeAs<Disconnect>(payload);
        case Opcode::Ping: return decodeAs<Ping>(payload);
        case Opcode::Pong: return decodeAs<Pong>(payload);
        case Opcode::Ack: return decodeAs<Ack>(payload);
        case Opcode::Error: return decodeAs<Error>(payload);
        case Opcode::RoomListRequest: return decodeAs<RoomListRequest>(payload);
        case Opcode::RoomList: return decodeAs<RoomList>(payload);
        case Opcode::RoomCreate: return decodeAs<RoomCreate>(payload);
        case Opcode::RoomJoin: return decodeAs<RoomJoin>(payload);
        case Opcode::RoomLeave: return decodeAs<RoomLeave>(payload);
        case Opcode::RoomState: return decodeAs<RoomState>(payload);
        case Opcode::PlayerReady: return decodeAs<PlayerReady>(payload);
        case Opcode::GameStart: return decodeAs<GameStart>(payload);
        case Opcode::GameLoaded: return decodeAs<GameLoaded>(payload);
        case Opcode::PlayerInput: return decodeAs<PlayerInput>(payload);
        case Opcode::WorldSnapshot: return decodeAs<WorldSnapshot>(payload);
        case Opcode::EntityDestroy: return decodeAs<EntityDestroy>(payload);
        case Opcode::PlayerStatus: return decodeAs<PlayerStatus>(payload);
        case Opcode::GameEvent: return decodeAs<GameEvent>(payload);
        case Opcode::GameOver: return decodeAs<GameOver>(payload);
    }
    return std::nullopt;
}

void rtnp::encode(Message const &message, std::vector<std::uint8_t> &out)
{
    Writer w(out);

    std::visit([&w](auto const &m) { write(w, m); }, message);
}

const char *rtnp::reasonToString(Reason reason)
{
    switch (reason) {
        case Reason::Quit: return "quit";
        case Reason::VersionMismatch: return "protocol version mismatch";
        case Reason::ServerFull: return "server full";
        case Reason::InvalidName: return "invalid name";
        case Reason::Timeout: return "timeout";
        case Reason::KickedMalformed: return "kicked (malformed packets)";
        case Reason::KickedFlood: return "kicked (flood)";
        case Reason::ServerShutdown: return "server shutdown";
        case Reason::RoomNotFound: return "room not found";
        case Reason::RoomFull: return "room full";
        case Reason::GameInProgress: return "game in progress";
        case Reason::InvalidRoomParams: return "invalid room parameters";
        case Reason::TooManyRooms: return "too many rooms";
    }
    return "unknown error";
}
