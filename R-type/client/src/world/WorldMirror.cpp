/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** WorldMirror
*/

#include <algorithm>
#include <cmath>
#include "WorldMirror.hpp"
#include "FixedPoint.hpp"
#include "Interpolation.hpp"
#include "NetEntity.hpp"

namespace
{
    rengine::Vector2f positionOf(rtnp::EntityState const &state)
    {
        return {rtnp::fromPos(state.x), rtnp::fromPos(state.y)};
    }
}

void rtype::WorldMirror::apply(rtnp::WorldSnapshot const &snapshot)
{
    // Older than the newest tick applied: dropped. Parts of the same tick are all applied.
    if (_newestTick && snapshot.serverTick < *_newestTick)
        return;
    double const time = snapshot.serverTick / static_cast<double>(rtnp::TICK_RATE);
    if (!_newestTick || snapshot.serverTick > *_newestTick) {
        _latestServerTime = time;
        if (!_renderTime || std::abs(*_renderTime - (time - INTERPOLATION_DELAY)) > RENDER_RESYNC)
            _renderTime = time - INTERPOLATION_DELAY;
    }
    _newestTick = snapshot.serverTick;

    for (auto const &state : snapshot.entities) {
        // A late snapshot never resurrects an entity whose destroy already arrived.
        if (_destroyed.contains(state.entityId))
            continue;
        if (state.type == rtnp::EntityType::PlayerShip && state.variant == _localSlot) {
            applyLocal(state, snapshot.lastInputSeq);
            continue;
        }
        auto it = _remotes.find(state.entityId);
        if (it == _remotes.end()) {
            if (_remotes.size() >= MAX_ENTITIES)
                continue;
            it = _remotes.emplace(state.entityId, Remote{.state = state}).first;
        }
        Remote &remote = it->second;
        remote.state = state;
        if (remote.samples.empty() || time > remote.samples.back().time)
            remote.samples.push_back({time, positionOf(state), {rtnp::fromVel(state.vx), rtnp::fromVel(state.vy)}});
        if (remote.entity)
            setFlags(*remote.entity, state.flags);
    }
}

void rtype::WorldMirror::applyLocal(rtnp::EntityState const &state, std::uint32_t lastInputSeq)
{
    if (!_local || _local->netId != state.entityId) {
        if (_local)
            killEntity(_local->entity);
        auto created = _factory.create(state);
        if (!created)
            return;
        _local = Local{state.entityId, *created};
        _prediction.attach(*created, positionOf(state));
    }
    _prediction.reconcile(positionOf(state), lastInputSeq);
    setFlags(_local->entity, state.flags);
}

void rtype::WorldMirror::destroy(rtnp::EntityDestroy const &message)
{
    for (auto const &destroyed : message.entities) {
        if (_destroyed.size() < MAX_REMEMBERED_DESTROYS)
            _destroyed.insert(destroyed.entityId);
        if (_local && _local->netId == destroyed.entityId) {
            killEntity(_local->entity);
            _local.reset();
            _prediction.detach();
            continue;
        }
        auto it = _remotes.find(destroyed.entityId);
        if (it == _remotes.end())
            continue;
        // Removed when the render clock reaches the newest snapshot, not before.
        if (it->second.entity)
            it->second.despawnAt = _latestServerTime;
        else
            _remotes.erase(it);
    }
}

void rtype::WorldMirror::updateRemotes(float dt)
{
    if (!_renderTime)
        return;
    double &now = *_renderTime;
    now += dt;
    now += (_latestServerTime - INTERPOLATION_DELAY - now) * RENDER_DRIFT_CORRECTION;

    for (auto it = _remotes.begin(); it != _remotes.end();) {
        auto &remote = it->second;
        auto &samples = remote.samples;
        if (remote.despawnAt && now >= *remote.despawnAt) {
            if (remote.entity)
                killEntity(*remote.entity);
            it = _remotes.erase(it);
            continue;
        }
        while (samples.size() >= 2 && samples[1].time <= now)
            samples.pop_front();
        if (samples.empty() || samples.front().time > now) {
            ++it;
            continue;
        }
        auto const &first = samples.front();
        rengine::Vector2f position;
        if (samples.size() >= 2) {
            auto const &second = samples[1];
            position = first.position + (second.position - first.position) * static_cast<float>((now - first.time) / (second.time - first.time));
        } else {
            // No newer snapshot yet: extrapolated with the last velocity, then frozen.
            double const ahead = std::min(now - first.time, MAX_EXTRAPOLATION);
            position = first.position + first.velocity * static_cast<float>(ahead * rtnp::TICK_RATE);
        }
        if (remote.entity) {
            moveEntity(*remote.entity, position);
        } else if (auto created = _factory.create(remote.state)) {
            remote.entity = *created;
            auto &interpolations = _engine.getRegistry().getComponents<rengine::Interpolation>();
            if (*created < interpolations.size() && interpolations[*created])
                *interpolations[*created] = rengine::Interpolation(position, 0.f);
        }
        ++it;
    }
}

void rtype::WorldMirror::clear()
{
    for (auto const &[netId, remote] : _remotes) {
        if (remote.entity)
            killEntity(*remote.entity);
    }
    if (_local)
        killEntity(_local->entity);
    _remotes.clear();
    _local.reset();
    _destroyed.clear();
    _prediction.reset();
    _newestTick.reset();
    _renderTime.reset();
    _latestServerTime = 0;
}

void rtype::WorldMirror::setFlags(std::size_t entity, std::uint8_t flags)
{
    auto &entities = _engine.getRegistry().getComponents<NetEntity>();

    if (entity < entities.size() && entities[entity])
        entities[entity]->flags = flags;
}

void rtype::WorldMirror::moveEntity(std::size_t entity, rengine::Vector2f position)
{
    auto &interpolations = _engine.getRegistry().getComponents<rengine::Interpolation>();

    if (entity < interpolations.size() && interpolations[entity])
        interpolations[entity]->retarget(interpolations[entity]->to, position);
}

void rtype::WorldMirror::killEntity(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    r.killEntity(r.entityFromIndex(entity));
}
