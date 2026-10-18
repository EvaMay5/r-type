/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Protocol
*/

#include <algorithm>
#include "Protocol.hpp"

namespace rtype::protocol
{
    namespace
    {
        rengine::PacketWriter header(MsgType type)
        {
            rengine::PacketWriter writer;

            writer.u16(MAGIC).u8(VERSION).u8(static_cast<std::uint8_t>(type));
            return writer;
        }

        template <typename T>
        std::optional<T> checked(rengine::PacketReader const &reader, T msg)
        {
            if (!reader.ok())
                return std::nullopt;
            return msg;
        }
    }

    rengine::PacketWriter encodeHello()
    {
        return header(MsgType::Hello);
    }

    rengine::PacketWriter encodeBye()
    {
        return header(MsgType::Bye);
    }

    rengine::PacketWriter encode(InputMsg const &msg)
    {
        rengine::PacketWriter writer = header(MsgType::Input);

        writer.u32(msg.seq).u8(msg.buttons).u8(msg.shots);
        return writer;
    }

    rengine::PacketWriter encode(WelcomeMsg const &msg)
    {
        rengine::PacketWriter writer = header(MsgType::Welcome);

        writer.u8(msg.playerId);
        return writer;
    }

    rengine::PacketWriter encode(RejectMsg const &msg)
    {
        rengine::PacketWriter writer = header(MsgType::Reject);

        writer.u8(static_cast<std::uint8_t>(msg.reason));
        return writer;
    }

    std::vector<rengine::PacketWriter> encodeSnapshot(std::uint32_t tick, std::uint32_t time, std::span<const EntityState> entities)
    {
        // At least one part, so an empty world still tells clients to clear theirs.
        std::size_t partCount = std::max<std::size_t>(1,
            (entities.size() + MAX_ENTITIES_PER_PART - 1) / MAX_ENTITIES_PER_PART);
        std::vector<rengine::PacketWriter> parts;

        partCount = std::min<std::size_t>(partCount, 255);
        for (std::size_t part = 0; part < partCount; ++part) {
            auto slice = entities.subspan(std::min(entities.size(), part * MAX_ENTITIES_PER_PART));
            slice = slice.first(std::min(slice.size(), MAX_ENTITIES_PER_PART));
            rengine::PacketWriter writer = header(MsgType::Snapshot);

            writer.u32(tick)
                .u32(time)
                .u8(static_cast<std::uint8_t>(part))
                .u8(static_cast<std::uint8_t>(partCount))
                .u8(static_cast<std::uint8_t>(slice.size()));
            for (auto const &entity : slice) {
                writer.u32(entity.netId)
                    .u8(static_cast<std::uint8_t>(entity.kind))
                    .u8(entity.owner)
                    .f32(entity.x)
                    .f32(entity.y)
                    .f32(entity.vx)
                    .f32(entity.vy);
            }
            parts.push_back(std::move(writer));
        }
        return parts;
    }

    std::optional<Header> decodeHeader(rengine::PacketReader &reader)
    {
        std::uint16_t magic = reader.u16();
        Header header{};

        header.version = reader.u8();
        header.type = static_cast<MsgType>(reader.u8());
        if (magic != MAGIC)
            return std::nullopt;
        return checked(reader, header);
    }

    std::optional<InputMsg> decodeInput(rengine::PacketReader &reader)
    {
        InputMsg msg{};

        msg.seq = reader.u32();
        msg.buttons = reader.u8();
        msg.shots = reader.u8();
        return checked(reader, msg);
    }

    std::optional<WelcomeMsg> decodeWelcome(rengine::PacketReader &reader)
    {
        WelcomeMsg msg{};

        msg.playerId = reader.u8();
        return checked(reader, msg);
    }

    std::optional<RejectMsg> decodeReject(rengine::PacketReader &reader)
    {
        RejectMsg msg{};

        msg.reason = static_cast<RejectReason>(reader.u8());
        return checked(reader, msg);
    }

    std::optional<SnapshotMsg> decodeSnapshot(rengine::PacketReader &reader)
    {
        SnapshotMsg msg{};

        msg.tick = reader.u32();
        msg.time = reader.u32();
        msg.part = reader.u8();
        msg.partCount = reader.u8();
        std::uint8_t count = reader.u8();
        if (!reader.ok() || msg.part >= msg.partCount || reader.remaining() < count * ENTITY_STATE_SIZE)
            return std::nullopt;
        msg.entities.reserve(count);
        for (std::uint8_t i = 0; i < count; ++i) {
            EntityState entity{};
            entity.netId = reader.u32();
            entity.kind = static_cast<EntityKind>(reader.u8());
            entity.owner = reader.u8();
            entity.x = reader.f32();
            entity.y = reader.f32();
            entity.vx = reader.f32();
            entity.vy = reader.f32();
            msg.entities.push_back(entity);
        }
        return checked(reader, std::move(msg));
    }
}
