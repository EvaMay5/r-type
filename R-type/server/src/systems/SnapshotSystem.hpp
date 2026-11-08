/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SnapshotSystem
*/

#ifndef SNAPSHOTSYSTEM_HPP_
#define SNAPSHOTSYSTEM_HPP_

#include <iostream>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"
#include "Transform.hpp"
#include "World.hpp"

namespace rtype {
    class SnapshotSystem : public rengine::ISystem
    {
    public:
        SnapshotSystem(World &world) :
            _world(world)
        {}
        ~SnapshotSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto const &ids = e.getRegistry().getComponents<rengine::NetworkIdentity>();
            auto const &transforms = e.getRegistry().getComponents<rengine::Transform>();
            auto const &inputs = e.getRegistry().getComponents<PlayerInput>();
            net::SnapshotPacket snapshot{.tick = _tick++, .ackInput = 0, .entities = {}};

            if (!_world.isPlaying())
                return;
            for (std::size_t i = 0; i < ids.size() && i < transforms.size(); ++i) {
                if (!ids[i] || !transforms[i])
                    continue;
                snapshot.entities.push_back(net::EntityState{
                    .netId = ids[i]->netId,
                    .type = static_cast<net::EntityType>(ids[i]->type),
                    .x = transforms[i]->position.x,
                    .y = transforms[i]->position.y,
                });
            }
            if (snapshot.entities.size() > net::MAX_SNAPSHOT_ENTITIES && !_warned) {
                std::cerr << "[Server] snapshot truncated to " << net::MAX_SNAPSHOT_ENTITIES
                          << " entities" << std::endl;
                _warned = true;
            }
            for (auto const &player : _world.players()) {
                auto const *client = _world.server().findClient(player.clientId);
                if (!client)
                    continue;
                auto const ship = player.ship;
                snapshot.ackInput =
                    ship && *ship < inputs.size() && inputs[*ship] ? inputs[*ship]->lastApplied : 0;
                _world.server().sendTo(client->endpoint, net::encode(snapshot));
            }
        }

    private:
        World &_world;
        std::uint32_t _tick = 0;
        bool _warned = false;
    };
}

#endif /* !SNAPSHOTSYSTEM_HPP_ */
