/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** WorldMirror
*/

#include "WorldMirror.hpp"
#include "FixedPoint.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "NetEntity.hpp"

void rtype::WorldMirror::apply(rtnp::WorldSnapshot const &snapshot)
{
    auto &r = _engine.getRegistry();
    auto &transforms = r.getComponents<rengine::Transform>();
    auto &velocities = r.getComponents<rengine::Velocity>();
    auto &netEntities = r.getComponents<NetEntity>();

    // Older than the newest tick applied: dropped. Parts of the same tick are all applied.
    if (_newestTick && snapshot.serverTick < *_newestTick)
        return;
    _newestTick = snapshot.serverTick;

    for (auto const &state : snapshot.entities) {
        // A late snapshot never resurrects an entity whose destroy already arrived.
        if (_destroyed.contains(state.entityId))
            continue;
        auto it = _entities.find(state.entityId);
        if (it == _entities.end()) {
            if (_entities.size() >= MAX_ENTITIES)
                continue;
            auto created = _factory.create(state);
            if (!created)
                continue;
            _entities.emplace(state.entityId, *created);
            if (state.type == rtnp::EntityType::PlayerShip && state.variant == _localSlot) {
                _prediction.attach(*created);
                _prediction.reconcile({rtnp::fromPos(state.x), rtnp::fromPos(state.y)}, snapshot.lastInputSeq);
            }
            continue;
        }
        std::size_t const i = it->second;
        if (i == _prediction.ship()) {
            _prediction.reconcile({rtnp::fromPos(state.x), rtnp::fromPos(state.y)}, snapshot.lastInputSeq);
        } else {
            if (i < transforms.size() && transforms[i])
                transforms[i]->position = {rtnp::fromPos(state.x), rtnp::fromPos(state.y)};
            if (i < velocities.size() && velocities[i])
                *velocities[i] = rengine::Velocity(rtnp::fromVel(state.vx), rtnp::fromVel(state.vy));
        }
        if (i < netEntities.size() && netEntities[i]) {
            netEntities[i]->flags = state.flags;
            netEntities[i]->lastUpdateTick = _engine.getTick();
        }
    }
}

void rtype::WorldMirror::destroy(rtnp::EntityDestroy const &message)
{
    auto &r = _engine.getRegistry();

    for (auto const &destroyed : message.entities) {
        if (_destroyed.size() < MAX_REMEMBERED_DESTROYS)
            _destroyed.insert(destroyed.entityId);
        auto it = _entities.find(destroyed.entityId);
        if (it == _entities.end())
            continue;
        if (it->second == _prediction.ship())
            _prediction.detach();
        r.killEntity(r.entityFromIndex(it->second));
        _entities.erase(it);
    }
}

void rtype::WorldMirror::clear()
{
    auto &r = _engine.getRegistry();

    for (auto const &[netId, index] : _entities)
        r.killEntity(r.entityFromIndex(index));
    _entities.clear();
    _destroyed.clear();
    _prediction.reset();
    _newestTick.reset();
}
