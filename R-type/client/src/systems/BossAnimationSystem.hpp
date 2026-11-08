/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BossAnimationSystem
*/

#ifndef BOSSANIMATIONSYSTEM_HPP_
#define BOSSANIMATIONSYSTEM_HPP_

#include <string>
#include <SFML/System/Clock.hpp>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Animation.hpp"
#include "AnimationSystem.hpp"
#include "BossVisual.hpp"
#include "Protocol.hpp"
#include "Sprite.hpp"

namespace rtype {
    // Plays the chest clip matching the replicated BossState and blinks while it is hit.
    class BossAnimationSystem : public rengine::ISystem
    {
    public:
        static constexpr int BLINK_MS = 40;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &visuals = r.getComponents<BossVisual>();
            auto &animations = r.getComponents<rengine::Animation>();
            auto &sprites = r.getComponents<rengine::Sprite>();
            bool const blinkOn = (_clock.getElapsedTime().asMilliseconds() / BLINK_MS) % 2 == 0;

            for (std::size_t i = 0;
                 i < visuals.size() && i < animations.size() && i < sprites.size(); ++i) {
                if (!visuals[i] || !animations[i] || !sprites[i])
                    continue;
                std::uint8_t const state = visuals[i]->state;
                rengine::AnimationSystem::play(*animations[i], clipFor(state));
                sprites[i]->visible = (state & net::BossHurt) == 0 || blinkOn;
            }
        }

    private:
        sf::Clock _clock;

        static std::string clipFor(std::uint8_t state)
        {
            switch (state & net::BossAnimationMask) {
            case net::BossOpening:
                return "open";
            case net::BossOpen:
                return "openIdle";
            case net::BossClosing:
                return "close";
            default:
                return "idle";
            }
        }
    };
}

#endif /* !BOSSANIMATIONSYSTEM_HPP_ */
