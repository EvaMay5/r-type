/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SnapshotSystem
*/

#ifndef SNAPSHOTSYSTEM_HPP_
#define SNAPSHOTSYSTEM_HPP_

#include <algorithm>
#include <cmath>
#include <iostream>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "Life.hpp"
#include "NetState.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"
#include "SceneManager.hpp"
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
            auto const &states = e.getRegistry().getComponents<NetState>();
            auto const &lives = e.getRegistry().getComponents<rengine::Life>();
            net::SnapshotPacket snapshot{
                .tick = _tick++, .ackInput = 0, .shipSpeed = SHIP_SPEED, .entities = {}};

            if (!_world.isPlaying() || e.getModule<rengine::SceneManager>().pending())
                return;
            std::size_t const count =
                _world.isWorldHidden() ? 0 : std::min(ids.size(), transforms.size());
            for (std::size_t i = 0; i < count; ++i) {
                if (!ids[i] || !transforms[i])
                    continue;
                snapshot.entities.push_back(net::EntityState{
                    .netId = ids[i]->netId,
                    .type = static_cast<net::EntityType>(ids[i]->type),
                    .x = transforms[i]->position.x,
                    .y = transforms[i]->position.y,
                    .state = i < states.size() && states[i] ? states[i]->value : std::uint8_t{0},
                    .health = healthPercent(i < lives.size() ? lives[i] : std::nullopt),
                });
            }
            if (snapshot.entities.size() > net::MAX_SNAPSHOT_ENTITIES && !_warned) {
                std::cerr << "[Server] snapshot truncated to " << net::MAX_SNAPSHOT_ENTITIES
                          << " entities" << std::endl;
                _warned = true;
            }
            for (auto const &player : _world.players()) {
                auto const client = _world.server().findClient(player.clientId);
                if (!client)
                    continue;
                auto const ship = player.ship;
                bool const hasShip = ship && *ship < inputs.size() && inputs[*ship];
                snapshot.ackInput = hasShip ? inputs[*ship]->lastApplied : 0;
                snapshot.shipSpeed = hasShip ? inputs[*ship]->speed : SHIP_SPEED;
                _world.server().sendTo(client->get().endpoint, net::encode(snapshot));
            }
        }

    private:
        World &_world;

        static std::uint8_t healthPercent(std::optional<rengine::Life> const &life)
        {
            if (!life || life->maxLife <= 0)
                return 0;
            float const percent = std::ceil(life->currentLife * 100.f / life->maxLife);
            return static_cast<std::uint8_t>(std::clamp(percent, 0.f, 100.f));
        }
        std::uint32_t _tick = 0;
        bool _warned = false;
    };
}

#endif /* !SNAPSHOTSYSTEM_HPP_ */
