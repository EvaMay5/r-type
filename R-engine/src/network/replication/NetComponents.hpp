/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetComponents
*/

#ifndef NETCOMPONENTS_HPP_
#define NETCOMPONENTS_HPP_

#include <cstdint>
#include <deque>
#include <SFML/System/Vector2.hpp>
#include "Protocol.hpp"

namespace rengine
{
    using ArchetypeId = std::uint16_t;
    using ComponentId = std::uint8_t;

    // Server side: add it to an entity to show it on every client. The
    // archetype tells clients how to build it (ReplicationRegistry::addArchetype).
    struct Replicated {
        ArchetypeId archetype = 0;
    };

    // Set by the engine on both sides: the entity's id on the network. Never
    // reused, unlike registry indices.
    struct NetworkId {
        std::uint32_t id = 0;
    };

    // The client that controls this entity. Server side, its ActionState is
    // filled from that client's inputs. Replicated to clients, so a client
    // can find its own entity (owner == NetClient::self()).
    struct NetOwner {
        PeerId peer = NO_PEER;
    };

    // Client side, added by the engine to replicated entities with a
    // Transform: their position is smoothed between snapshots by the
    // InterpolationSystem instead of jumping 30 times per second.
    struct Interpolation {
        struct Sample {
            double tick;
            sf::Vector2f position;
        };
        static constexpr std::size_t MAX_SAMPLES = 16;
        std::deque<Sample> samples;

        void push(double tick, sf::Vector2f position)
        {
            if (!samples.empty() && tick <= samples.back().tick)
                return;
            samples.push_back({tick, position});
            if (samples.size() > MAX_SAMPLES)
                samples.pop_front();
        }
    };
}

#endif /* !NETCOMPONENTS_HPP_ */
