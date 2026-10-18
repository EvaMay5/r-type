/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Shared
*/

#ifndef SHARED_HPP_
#define SHARED_HPP_

#include <cstdint>
#include <string>
#include "ActionState.hpp"
#include "Engine.hpp"

// What the R-Type client and server must agree on. The engine does the
// networking; the game only declares its ids, components and messages here.
namespace rtype
{
    inline constexpr std::uint32_t GAME_ID = 0x52545950; // "RTYP"
    inline constexpr std::uint16_t DEFAULT_PORT = 4242;
    inline constexpr std::size_t MAX_PLAYERS = 4;
    inline constexpr sf::Vector2f WORLD_SIZE{800.f, 450.f};

    namespace actions {
        inline constexpr std::uint32_t Fire = rengine::actions::Custom << 0;
    }

    // How a client builds each replicated entity (see client/src/game/Archetypes.cpp).
    namespace archetype {
        inline constexpr rengine::ArchetypeId Ship = 1;
        inline constexpr rengine::ArchetypeId PlayerMissile = 2;
        inline constexpr rengine::ArchetypeId Enemy = 3;
        inline constexpr rengine::ArchetypeId EnemyMissile = 4;
    }

    // Which player (0-3) a ship belongs to: gives its color.
    struct PlayerSlot {
        std::uint8_t slot = 0;
        template <class Ar> bool serialize(Ar &ar) { return ar(slot); }
    };

    // ---- Game messages (ids 32+) ----

    struct PlayerJoined {
        rengine::PeerId peer = rengine::NO_PEER;
        std::uint8_t slot = 0;
        std::string name;
        template <class Ar> bool serialize(Ar &ar) { return ar(peer) && ar(slot) && ar.string(name, 16); }
    };

    struct PlayerLeft {
        rengine::PeerId peer = rengine::NO_PEER;
        std::string name;
        rengine::DisconnectReason reason = rengine::DisconnectReason::Quit;
        template <class Ar> bool serialize(Ar &ar) { return ar(peer) && ar.string(name, 16) && ar(reason); }
    };

    // Registers the shared components, replicated components and messages.
    // Must be called the same way by the client and the server.
    void registerShared(rengine::Engine &engine);
}

#endif /* !SHARED_HPP_ */
