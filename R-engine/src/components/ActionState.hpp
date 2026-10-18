/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ActionState
*/

#ifndef ACTIONSTATE_HPP_
#define ACTIONSTATE_HPP_

#include <cstdint>

namespace rengine {
    // Action bits understood by the engine systems. A game defines its own
    // from Custom (e.g. `constexpr std::uint32_t Fire = rengine::actions::Custom << 0;`).
    namespace actions {
        inline constexpr std::uint32_t Up = 1u << 0;
        inline constexpr std::uint32_t Down = 1u << 1;
        inline constexpr std::uint32_t Left = 1u << 2;
        inline constexpr std::uint32_t Right = 1u << 3;
        inline constexpr std::uint32_t Custom = 1u << 8;
    }

    // What the entity's controller wants to do this tick. Filled from the
    // keyboard for a LocalPlayer, or from the network for a remote player
    // (NetOwner), so gameplay systems never care where inputs come from.
    struct ActionState {
        std::uint32_t bits = 0;
        std::uint32_t previous = 0;

        bool isDown(std::uint32_t action) const { return bits & action; }
        bool justPressed(std::uint32_t action) const { return (bits & action) && !(previous & action); }
        bool justReleased(std::uint32_t action) const { return !(bits & action) && (previous & action); }
        void set(std::uint32_t newBits) { previous = bits; bits = newBits; }
    };
}

#endif /* !ACTIONSTATE_HPP_ */
