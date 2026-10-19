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
#include "Protocol.hpp"
#include "Transform.hpp"

namespace rtype
{
    class SnapshotSystem : public rengine::ISystem
    {
    public:
        SnapshotSystem(GameServer &server) : _server(server) {}
        ~SnapshotSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto const &ids = e.getRegistry().getComponents<rengine::NetworkIdentity>();
            auto const &transforms = e.getRegistry().getComponents<rengine::Transform>();
            net::SnapshotPacket snapshot{.tick = _tick++, .entities = {}};

            if (_server.clients().empty())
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
                std::cerr << "[Server] snapshot truncated to " << net::MAX_SNAPSHOT_ENTITIES << " entities" << std::endl;
                _warned = true;
            }
            _server.broadcast(net::encode(snapshot));
        }

    private:
        GameServer &_server;
        std::uint32_t _tick = 0;
        bool _warned = false;
    };
}

#endif /* !SNAPSHOTSYSTEM_HPP_ */
