/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ClientReplication
*/

#include "ClientReplication.hpp"
#include "Engine.hpp"
#include "NetComponents.hpp"
#include "Transform.hpp"

bool rengine::ClientReplication::onSpawn(std::span<const std::uint8_t> payload)
{
    auto &r = _engine.getRegistry();
    auto &replication = _engine.getReplication();
    net::ByteReader reader(payload);
    std::uint16_t count = 0;

    if (!reader(count))
        return false;
    for (std::uint16_t i = 0; i < count; ++i) {
        std::uint32_t netId = 0;
        ArchetypeId archetype = 0;
        PeerId owner = NO_PEER;
        if (!reader(netId) || !reader(archetype) || !reader(owner))
            return false;
        if (_entities.contains(netId) || _entities.size() >= MAX_ENTITIES) {
            if (!replication.readComponents(r, nullptr, reader))
                return false;
            continue;
        }
        entity_t entity = r.spawnEntity();
        _entities.emplace(netId, entity);
        r.addComponent(entity, NetworkId{netId});
        if (owner != NO_PEER)
            r.addComponent(entity, NetOwner{owner});
        if (!replication.readComponents(r, &entity, reader))
            return false;
        if (auto const *setup = replication.archetype(archetype))
            (*setup)(_engine, entity);
        auto const &transforms = r.getComponents<Transform>();
        if (entity < transforms.size() && transforms[entity])
            r.addComponent(entity, Interpolation{});
    }
    return reader.finished();
}

bool rengine::ClientReplication::onDestroy(std::span<const std::uint8_t> payload)
{
    auto &r = _engine.getRegistry();
    net::ByteReader reader(payload);
    std::uint16_t count = 0;

    if (!reader(count))
        return false;
    for (std::uint16_t i = 0; i < count; ++i) {
        std::uint32_t netId = 0;
        if (!reader(netId))
            return false;
        auto it = _entities.find(netId);
        if (it == _entities.end())
            continue;
        r.markForDestroy(r.entityFromIndex(it->second));
        _entities.erase(it);
    }
    return reader.finished();
}

bool rengine::ClientReplication::onSnapshot(std::span<const std::uint8_t> payload)
{
    auto &r = _engine.getRegistry();
    auto &replication = _engine.getReplication();
    net::ByteReader reader(payload);
    std::uint32_t tick = 0;
    std::uint32_t lastInput = 0;
    std::uint8_t part = 0;
    std::uint8_t partCount = 0;
    std::uint16_t count = 0;

    if (!reader(tick) || !reader(lastInput) || !reader(part) || !reader(partCount) || !reader(count))
        return false;
    if (partCount == 0 || part >= partCount)
        return false;
    // Older than what we already applied: a newer state replaced it.
    if (_hasTick && tick < _newestTick)
        return true;
    _hasTick = true;
    _newestTick = tick;
    _lastProcessedInput = lastInput;
    auto &interpolations = r.getComponents<Interpolation>();
    for (std::uint16_t i = 0; i < count; ++i) {
        std::uint32_t netId = 0;
        if (!reader(netId))
            return false;
        auto it = _entities.find(netId);
        // Unknown: its Spawn has not arrived yet, or it was destroyed.
        std::optional<entity_t> entity = it == _entities.end() ? std::nullopt : std::optional(r.entityFromIndex(it->second));
        if (!replication.readComponents(r, entity ? &*entity : nullptr, reader))
            return false;
        if (!entity || *entity >= interpolations.size() || !interpolations[*entity])
            continue;
        auto const &transform = r.getComponents<Transform>()[*entity];
        if (transform)
            interpolations[*entity]->push(tick, transform->position);
    }
    return reader.finished();
}

void rengine::ClientReplication::clear()
{
    auto &r = _engine.getRegistry();

    for (auto const &[netId, index] : _entities)
        r.markForDestroy(r.entityFromIndex(index));
    _entities.clear();
    _hasTick = false;
    _newestTick = 0;
}

std::optional<rengine::entity_t> rengine::ClientReplication::find(std::uint32_t netId) const
{
    auto it = _entities.find(netId);
    if (it == _entities.end())
        return std::nullopt;
    return _engine.getRegistry().entityFromIndex(it->second);
}
