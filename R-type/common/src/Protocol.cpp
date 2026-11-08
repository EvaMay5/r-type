/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Protocol
*/

#include <algorithm>
#include "Protocol.hpp"
#include "Serializer.hpp"

namespace {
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
    w.write(packet.clientId);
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

    w.write(packet.tick)
        .write(packet.ackInput)
        .write(packet.shipSpeed)
        .write(static_cast<std::uint16_t>(count));
    for (std::size_t i = 0; i < count; ++i) {
        auto const &e = packet.entities[i];
        w.write(e.netId)
            .write(static_cast<std::uint8_t>(e.type))
            .write(e.x)
            .write(e.y)
            .write(e.state)
            .write(e.health);
    }
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(RoomListPacket const &packet)
{
    auto w = header(PacketType::RoomList);
    auto count = std::min<std::size_t>(packet.rooms.size(), 255);

    w.write(static_cast<std::uint8_t>(count));
    for (std::size_t i = 0; i < count; ++i) {
        auto const &room = packet.rooms[i];
        w.write(room.roomId)
            .write(room.players)
            .write(room.maxPlayers)
            .write(static_cast<std::uint8_t>(room.phase));
    }
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(RoomCreatePacket const &packet)
{
    auto w = header(PacketType::RoomCreate);
    w.write(packet.maxPlayers);
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(RoomJoinPacket const &packet)
{
    auto w = header(PacketType::RoomJoin);
    w.write(packet.roomId);
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(ReadyPacket const &packet)
{
    auto w = header(PacketType::Ready);
    w.write(static_cast<std::uint8_t>(packet.ready));
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(SelectLevelPacket const &packet)
{
    auto w = header(PacketType::SelectLevel);
    w.write(packet.level);
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(RoomStatePacket const &packet)
{
    auto w = header(PacketType::RoomState);
    auto count = std::min(packet.members.size(), MAX_PLAYERS);

    w.write(packet.roomId)
        .write(packet.ownerClientId)
        .write(packet.maxPlayers)
        .write(static_cast<std::uint8_t>(packet.phase))
        .write(packet.level)
        .write(static_cast<std::uint8_t>(count));
    for (std::size_t i = 0; i < count; ++i) {
        auto const &m = packet.members[i];
        w.write(m.clientId)
            .write(m.slot)
            .write(static_cast<std::uint8_t>(m.ready))
            .write(m.shipNetId);
    }
    auto const sceneSize = std::min(packet.scene.size(), MAX_SCENE_NAME);
    w.write(static_cast<std::uint8_t>(sceneSize));
    for (std::size_t i = 0; i < sceneSize; ++i)
        w.write(static_cast<std::uint8_t>(packet.scene[i]));
    return w.take();
}

std::vector<std::uint8_t> rtype::net::encode(RoomErrorPacket const &packet)
{
    auto w = header(PacketType::RoomError);
    w.write(static_cast<std::uint8_t>(packet.code));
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
    if (type < static_cast<std::uint8_t>(PacketType::Connect) ||
        type > static_cast<std::uint8_t>(PacketType::SelectLevel))
        return std::nullopt;
    return static_cast<PacketType>(type);
}

std::optional<rtype::net::WelcomePacket>
rtype::net::decodeWelcome(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::Welcome);
    WelcomePacket packet{};

    if (!r || !r->read(packet.clientId))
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

std::optional<rtype::net::SnapshotPacket>
rtype::net::decodeSnapshot(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::Snapshot);
    SnapshotPacket packet{};
    std::uint16_t count = 0;

    if (!r || !r->read(packet.tick) || !r->read(packet.ackInput) || !r->read(packet.shipSpeed) ||
        !r->read(count))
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
        r->read(e.state);
        r->read(e.health);
        e.type = static_cast<EntityType>(type);
        packet.entities.push_back(e);
    }
    return packet;
}

std::optional<rtype::net::RoomListPacket>
rtype::net::decodeRoomList(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::RoomList);
    RoomListPacket packet{};
    std::uint8_t count = 0;

    if (!r || !r->read(count) || r->remaining() < count * ROOM_INFO_SIZE)
        return std::nullopt;
    packet.rooms.reserve(count);
    for (std::uint8_t i = 0; i < count; ++i) {
        RoomInfo room{};
        std::uint8_t phase = 0;
        r->read(room.roomId);
        r->read(room.players);
        r->read(room.maxPlayers);
        r->read(phase);
        if (phase > static_cast<std::uint8_t>(RoomPhase::InGame))
            return std::nullopt;
        room.phase = static_cast<RoomPhase>(phase);
        packet.rooms.push_back(room);
    }
    return packet;
}

std::optional<rtype::net::RoomCreatePacket>
rtype::net::decodeRoomCreate(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::RoomCreate);
    RoomCreatePacket packet{};

    if (!r || !r->read(packet.maxPlayers))
        return std::nullopt;
    return packet;
}

std::optional<rtype::net::RoomJoinPacket>
rtype::net::decodeRoomJoin(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::RoomJoin);
    RoomJoinPacket packet{};

    if (!r || !r->read(packet.roomId))
        return std::nullopt;
    return packet;
}

std::optional<rtype::net::ReadyPacket> rtype::net::decodeReady(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::Ready);
    std::uint8_t ready = 0;

    if (!r || !r->read(ready))
        return std::nullopt;
    return ReadyPacket{ready != 0};
}

std::optional<rtype::net::SelectLevelPacket>
rtype::net::decodeSelectLevel(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::SelectLevel);
    SelectLevelPacket packet{};

    if (!r || !r->read(packet.level))
        return std::nullopt;
    return packet;
}

std::optional<rtype::net::RoomStatePacket>
rtype::net::decodeRoomState(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::RoomState);
    RoomStatePacket packet{};
    std::uint8_t phase = 0;
    std::uint8_t count = 0;

    if (!r || !r->read(packet.roomId) || !r->read(packet.ownerClientId) ||
        !r->read(packet.maxPlayers) || !r->read(phase) || !r->read(packet.level) || !r->read(count))
        return std::nullopt;
    if (phase > static_cast<std::uint8_t>(RoomPhase::InGame) || packet.level < 1 ||
        packet.level > LEVEL_COUNT || count > MAX_PLAYERS ||
        r->remaining() < count * ROOM_MEMBER_SIZE)
        return std::nullopt;
    packet.phase = static_cast<RoomPhase>(phase);
    packet.members.reserve(count);
    for (std::uint8_t i = 0; i < count; ++i) {
        RoomMember m{};
        std::uint8_t ready = 0;
        r->read(m.clientId);
        r->read(m.slot);
        r->read(ready);
        r->read(m.shipNetId);
        m.ready = ready != 0;
        packet.members.push_back(m);
    }
    std::uint8_t sceneSize = 0;
    if (!r->read(sceneSize) || r->remaining() < sceneSize)
        return std::nullopt;
    packet.scene.reserve(sceneSize);
    for (std::uint8_t i = 0; i < sceneSize; ++i) {
        std::uint8_t c = 0;
        r->read(c);
        packet.scene.push_back(static_cast<char>(c));
    }
    return packet;
}

std::optional<rtype::net::RoomErrorPacket>
rtype::net::decodeRoomError(std::span<const std::uint8_t> data)
{
    auto r = body(data, PacketType::RoomError);
    std::uint8_t code = 0;

    if (!r || !r->read(code))
        return std::nullopt;
    return RoomErrorPacket{static_cast<RoomErrorCode>(code)};
}
