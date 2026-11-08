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
    class HitFlashSystem : public rengine::ISystem
    {
    public:
        static constexpr int FLASH_MS = 160;
        static constexpr int BLINK_MS = 40;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &flashes = r.getComponents<HitFlash>();
            auto &sprites = r.getComponents<rengine::Sprite>();

            for (std::size_t i = 0; i < flashes.size() && i < sprites.size(); ++i) {
                if (!flashes[i] || !sprites[i] || !flashes[i]->flashing)
                    continue;
                int const elapsed = flashes[i]->since.getElapsedTime().asMilliseconds();
                if (elapsed >= FLASH_MS)
                    flashes[i]->flashing = false;
                sprites[i]->visible = !flashes[i]->flashing || elapsed / BLINK_MS % 2 == 1;
            }
        }
    };
}

#endif /* !HITFLASHSYSTEM_HPP_ */
