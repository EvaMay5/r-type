/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerReplication
*/

#include <iostream>
#include "ServerReplication.hpp"
#include "Engine.hpp"
#include "EntityDestroyed.hpp"
#include "NetComponents.hpp"

rengine::ServerReplication::ServerReplication(Engine &engine, NetServer &server) :
    _engine(engine), _server(server)
{
    _engine.getEventBus().subscribe<EntityDestroyed>([this](EntityDestroyed const &event) {
        auto const &ids = _engine.getRegistry().getComponents<NetworkId>();
        if (event.entity < ids.size() && ids[event.entity])
            _destroyed.push_back(ids[event.entity]->id);
    });
}

void rengine::ServerReplication::onPeerConnected(PeerId peer)
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<NetworkId>();
    std::vector<std::vector<std::uint8_t>> entries;

    for (std::size_t i = 0; i < ids.size(); ++i)
        if (ids[i] && r.isAlive(i))
            entries.push_back(spawnEntry(i));
    sendBatches(net::msg::Spawn, entries, peer);
}

void rengine::ServerReplication::update()
{
    auto &r = _engine.getRegistry();
    auto const &replicated = r.getComponents<Replicated>();
    bool const listening = _server.isListening();

    // Destroy before Spawn: a registry index freed this tick may be reused below.
    if (listening && !_destroyed.empty()) {
        std::vector<std::vector<std::uint8_t>> entries;
        for (std::uint32_t id : _destroyed)
            entries.push_back(net::toBytes(id));
        sendBatches(net::msg::Destroy, entries, NO_PEER);
    }
    _destroyed.clear();

    std::vector<std::vector<std::uint8_t>> spawns;
    for (std::size_t i = 0; i < replicated.size(); ++i) {
        auto const &ids = r.getComponents<NetworkId>();
        if (!replicated[i] || (i < ids.size() && ids[i]))
            continue;
        r.addComponent(r.entityFromIndex(i), NetworkId{_nextNetId++});
        spawns.push_back(spawnEntry(i));
    }
    if (!listening)
        return;
    sendBatches(net::msg::Spawn, spawns, NO_PEER);

    auto const &config = _engine.getConfig();
    unsigned const interval = std::max(1u, config.tickRate / std::max(1u, config.snapshotRate));
    if (_engine.getTick() % interval != 0 || _server.peers().empty())
        return;
    auto const &ids = r.getComponents<NetworkId>();
    std::vector<std::vector<std::uint8_t>> entries;
    for (std::size_t i = 0; i < ids.size() && i < replicated.size(); ++i)
        if (ids[i] && replicated[i])
            entries.push_back(snapshotEntry(i));

    // Snapshot payload: u32 tick, u32 last input seq of this peer, u8 part, u8 part count.
    constexpr std::size_t PREFIX = 10;
    auto parts = pack(entries, PREFIX);
    if (parts.empty())
        parts.emplace_back(PREFIX + 2, 0);
    if (parts.size() > 255) {
        std::cerr << "[Network] snapshot too big, truncated to 255 parts" << std::endl;
        parts.resize(255);
    }
    auto const tick = static_cast<std::uint32_t>(_engine.getTick());
    for (PeerId peer : _server.peers()) {
        for (std::size_t p = 0; p < parts.size(); ++p) {
            std::vector<std::uint8_t> prefix;
            net::ByteWriter writer(prefix);
            writer(tick);
            writer(_server.lastInputSeq(peer));
            writer(static_cast<std::uint8_t>(p));
            writer(static_cast<std::uint8_t>(parts.size()));
            std::copy(prefix.begin(), prefix.end(), parts[p].begin());
            _server.sendRaw(peer, net::msg::Snapshot, parts[p], false);
        }
    }
}

std::vector<std::uint8_t> rengine::ServerReplication::spawnEntry(std::size_t index) const
{
    auto &r = _engine.getRegistry();
    auto const &ids = r.getComponents<NetworkId>();
    auto const &replicated = r.getComponents<Replicated>();
    auto const &owners = r.getComponents<NetOwner>();
    std::vector<std::uint8_t> out;
    net::ByteWriter writer(out);

    // u32 network id, u16 archetype, u16 owner, components
    writer(ids[index]->id);
    writer(index < replicated.size() && replicated[index] ? replicated[index]->archetype : ArchetypeId{0});
    writer(index < owners.size() && owners[index] ? owners[index]->peer : NO_PEER);
    _engine.getReplication().writeComponents(r, index, writer);
    return out;
}

std::vector<std::uint8_t> rengine::ServerReplication::snapshotEntry(std::size_t index) const
{
    auto &r = _engine.getRegistry();
    std::vector<std::uint8_t> out;
    net::ByteWriter writer(out);

    // u32 network id, components
    writer(r.getComponents<NetworkId>()[index]->id);
    _engine.getReplication().writeComponents(r, index, writer);
    return out;
}

std::vector<std::vector<std::uint8_t>> rengine::ServerReplication::pack(
    std::vector<std::vector<std::uint8_t>> const &entries, std::size_t prefixSize)
{
    std::vector<std::vector<std::uint8_t>> payloads;
    std::vector<std::uint8_t> current;
    std::uint16_t count = 0;

    auto finish = [&] {
        if (count == 0)
            return;
        current[prefixSize] = static_cast<std::uint8_t>(count >> 8);
        current[prefixSize + 1] = static_cast<std::uint8_t>(count);
        payloads.push_back(std::move(current));
        current.clear();
        count = 0;
    };
    for (auto const &entry : entries) {
        if (prefixSize + 2 + entry.size() > net::MAX_PAYLOAD_SIZE) {
            std::cerr << "[Network] replicated entity too big for one datagram, skipped" << std::endl;
            continue;
        }
        if (count > 0 && current.size() + entry.size() > net::MAX_PAYLOAD_SIZE)
            finish();
        if (count == 0)
            current.assign(prefixSize + 2, 0);
        current.insert(current.end(), entry.begin(), entry.end());
        ++count;
    }
    finish();
    return payloads;
}

void rengine::ServerReplication::sendBatches(std::uint8_t msgId, std::vector<std::vector<std::uint8_t>> const &entries,
    PeerId to)
{
    for (auto const &payload : pack(entries, 0)) {
        if (to == NO_PEER)
            _server.broadcastRaw(msgId, payload, true);
        else
            _server.sendRaw(to, msgId, payload, true);
    }
}
