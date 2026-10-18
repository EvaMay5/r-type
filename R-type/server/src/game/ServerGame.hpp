/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerGame
*/

#ifndef SERVERGAME_HPP_
#define SERVERGAME_HPP_

#include <array>
#include <cstdint>
#include <optional>
#include <vector>
#include "Engine.hpp"
#include "Shared.hpp"

namespace rtype
{
    // R-Type rules on the server: one ship per connected player (slot = color),
    // respawn after death, and telling everyone who joins and leaves.
    // Everything network-related (sessions, inputs, replication) is done by the engine.
    class ServerGame
    {
    public:
        static constexpr std::uint64_t RESPAWN_DELAY = 2 * 60;

        explicit ServerGame(rengine::Engine &engine);

        // Once per tick (Engine::run callback).
        void update();

    private:
        struct Respawn {
            rengine::PeerId peer;
            std::uint64_t tick;
        };

        rengine::Engine &_engine;
        std::array<rengine::PeerId, MAX_PLAYERS> _slots{};
        std::vector<Respawn> _respawns;

        void onPeerConnected(rengine::PeerConnected const &event);
        void onPeerDisconnected(rengine::PeerDisconnected const &event);
        void onDeath(rengine::entity_t entity);
        std::optional<std::uint8_t> slotOf(rengine::PeerId peer) const;
        std::optional<rengine::entity_t> shipOf(rengine::PeerId peer);
    };
}

#endif /* !SERVERGAME_HPP_ */
