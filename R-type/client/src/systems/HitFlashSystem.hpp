/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** HitFlashSystem
*/

#ifndef HITFLASHSYSTEM_HPP_
#define HITFLASHSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "HitFlash.hpp"
#include "Sprite.hpp"

namespace rtype {
    // Blinks a sprite every BLINK_MS for DURATION_MS after a hit, then leaves it visible.
    class HitFlashSystem : public rengine::ISystem
    {
    public:
        static constexpr int BLINK_MS = 40;
        static constexpr int DURATION_MS = 160;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &flashes = r.getComponents<HitFlash>();
            auto &sprites = r.getComponents<rengine::Sprite>();

            for (std::size_t i = 0; i < flashes.size() && i < sprites.size(); ++i) {
                if (!flashes[i] || !sprites[i] || !flashes[i]->flashing)
                    continue;
                int const elapsed = flashes[i]->since.getElapsedTime().asMilliseconds();
                if (elapsed >= DURATION_MS) {
                    flashes[i]->flashing = false;
                    sprites[i]->visible = true;
                    continue;
                }
                sprites[i]->visible = (elapsed / BLINK_MS) % 2 == 1;
            }
        }
    };
}

#endif /* !HITFLASHSYSTEM_HPP_ */
