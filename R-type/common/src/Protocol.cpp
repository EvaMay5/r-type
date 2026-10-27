/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Protocol
*/

#include <algorithm>
#include "Protocol.hpp"
#include "Serializer.hpp"

namespace
{
    using namespace rtype::net;

    rengine::ByteWriter header(PacketType type)
    {
        rengine::ByteWriter w;
        w.write(MAGIC).write(VERSION).write(static_cast<std::uint8_t>(type));
        return w;
    }

    std::optional<rengine::ByteReader> body(std::span<const std::uint8_t> data, PacketType type)
    {
        if (decodeType(data) != type)
            return std::nullopt;
        return rengine::ByteReader(data.subspan(HEADER_SIZE));
    }
}

std::vector<std::uint8_t> rtype::net::encode(PacketType type)
{
    return header(type).take();
}

std::vector<std::uint8_t> rtype::net::encode(WelcomePacket const &packet)
{
    auto w = header(PacketType::Welcome);
    w.write(packet.playerNetId);
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(InputPacket const &packet)
{
    auto w = header(PacketType::Input);
    w.write(packet.sequence).write(packet.keys);
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(SnapshotPacket const &packet)
{
    auto w = header(PacketType::Snapshot);
    auto count = std::min(packet.entities.size(), MAX_SNAPSHOT_ENTITIES);

    w.write(packet.tick).write(packet.ackInput).write(static_cast<std::uint16_t>(count));
    for (std::size_t i = 0; i < count; ++i) {
        auto const &e = packet.entities[i];
        w.write(e.netId).write(static_cast<std::uint8_t>(e.type)).write(e.x).write(e.y);
    }
    return w.take();
}

std::optional<rtype::net::PacketType> rtype::net::decodeType(std::span<const std::uint8_t> data)
{
    rengine::ByteReader r(data);
    std::uint16_t magic = 0;
    std::uint8_t version = 0;
    std::uint8_t type = 0;

    if (!r.read(magic) || !r.read(version) || !r.read(type))
        return std::nullopt;
    if (magic != MAGIC || version != VERSION)
        return std::nullopt;
    if (type < static_cast<std::uint8_t>(PacketType::Connect) || type > static_cast<std::uint8_t>(PacketType::ServerFull))
        return std::nullopt;
    return static_cast<PacketType>(type);
}

std::optional<rtype::net::WelcomePacket> rtype::net::decodeWelcome(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::Welcome);
    WelcomePacket packet{};

    if (!r || !r->read(packet.playerNetId))
        return std::nullopt;
    return packet;
}

std::optional<rtype::net::InputPacket> rtype::net::decodeInput(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::Input);
    InputPacket packet{};

    if (!r || !r->read(packet.sequence) || !r->read(packet.keys))
        return std::nullopt;
    return packet;
}

std::optional<rtype::net::SnapshotPacket> rtype::net::decodeSnapshot(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::Snapshot);
    SnapshotPacket packet{};
    std::uint16_t count = 0;

    if (!r || !r->read(packet.tick) || !r->read(packet.ackInput) || !r->read(count))
        return std::nullopt;
    if (r->remaining() < count * ENTITY_STATE_SIZE)
        return std::nullopt;
    packet.entities.reserve(count);
    for (std::uint16_t i = 0; i < count; ++i) {
        EntityState e{};
        std::uint8_t type = 0;
        r->read(e.netId);
        r->read(type);
        r->read(e.x);
        r->read(e.y);
        e.type = static_cast<EntityType>(type);
        packet.entities.push_back(e);
    }
    return packet;
}
