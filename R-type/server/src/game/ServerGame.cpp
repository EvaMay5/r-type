/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerGame
*/

#include <algorithm>
#include <iostream>
#include "ServerGame.hpp"
#include "DeathEvent.hpp"
#include "EnemyGun.hpp"
#include "EnemySystem.hpp"
#include "NetComponents.hpp"
#include "Spawner.hpp"
#include "WeaponSystem.hpp"

rtype::ServerGame::ServerGame(rengine::Engine &engine) : _engine(engine)
{
    auto &r = engine.getRegistry();
    auto &bus = engine.getEventBus();

    r.registerComponent<Weapon>();
    r.registerComponent<EnemyGun>();
    engine.registerSystem(std::make_unique<WeaponSystem>());
    engine.registerSystem(std::make_unique<EnemySystem>());

    bus.subscribe<rengine::PeerConnected>([this](auto const &e) { onPeerConnected(e); });
    bus.subscribe<rengine::PeerDisconnected>([this](auto const &e) { onPeerDisconnected(e); });
    bus.subscribe<rengine::DeathEvent>([this](auto const &e) { onDeath(e.entity); });
}

void rtype::ServerGame::update()
{
    auto const tick = _engine.getTick();

    for (auto const &respawn : _respawns)
        if (respawn.tick <= tick)
            if (auto slot = slotOf(respawn.peer))
                spawn::ship(_engine, respawn.peer, *slot);
    std::erase_if(_respawns, [tick](Respawn const &r) { return r.tick <= tick; });
}

void rtype::ServerGame::onPeerConnected(rengine::PeerConnected const &event)
{
    auto &server = _engine.getNetServer();
    auto free = std::find(_slots.begin(), _slots.end(), rengine::NO_PEER);

    if (free == _slots.end()) {
        server.kick(event.peer, rengine::DisconnectReason::ServerFull);
        return;
    }
    *free = event.peer;
    auto const slot = static_cast<std::uint8_t>(free - _slots.begin());
    spawn::ship(_engine, event.peer, slot);
    server.broadcast(PlayerJoined{event.peer, slot, event.name});
}

void rtype::ServerGame::onPeerDisconnected(rengine::PeerDisconnected const &event)
{
    if (auto ship = shipOf(event.peer))
        _engine.getRegistry().markForDestroy(*ship);
    std::replace(_slots.begin(), _slots.end(), event.peer, rengine::NO_PEER);
    std::erase_if(_respawns, [&](Respawn const &r) { return r.peer == event.peer; });
    // Timeout means the client crashed or lost its network: the others are told.
    _engine.getNetServer().broadcast(PlayerLeft{event.peer, event.name, event.reason});
}

void rtype::ServerGame::onDeath(rengine::entity_t entity)
{
    auto &r = _engine.getRegistry();
    auto const &owners = r.getComponents<rengine::NetOwner>();

    r.markForDestroy(entity);
    if (entity < owners.size() && owners[entity])
        _respawns.push_back({owners[entity]->peer, _engine.getTick() + RESPAWN_DELAY});
}

std::optional<std::uint8_t> rtype::ServerGame::slotOf(rengine::PeerId peer) const
{
    auto it = std::find(_slots.begin(), _slots.end(), peer);
    if (peer == rengine::NO_PEER || it == _slots.end())
        return std::nullopt;
    return static_cast<std::uint8_t>(it - _slots.begin());
}

std::optional<rengine::entity_t> rtype::ServerGame::shipOf(rengine::PeerId peer)
{
    auto &r = _engine.getRegistry();
    auto const &owners = r.getComponents<rengine::NetOwner>();

    for (std::size_t i = 0; i < owners.size(); ++i)
        if (owners[i] && owners[i]->peer == peer)
            return r.entityFromIndex(i);
    return std::nullopt;
}
