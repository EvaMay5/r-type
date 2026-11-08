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
    // Plays the boss clip matching its state, and makes it blink while it is hurt.
    class BossAnimationSystem : public rengine::ISystem
    {
    public:
        static constexpr int BLINK_MS = 40;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &bosses = r.getComponents<BossVisual>();
            auto &animations = r.getComponents<rengine::Animation>();
            auto &sprites = r.getComponents<rengine::Sprite>();
            bool const blinkOff = _clock.getElapsedTime().asMilliseconds() / BLINK_MS % 2 == 0;

            for (std::size_t i = 0;
                 i < bosses.size() && i < animations.size() && i < sprites.size(); ++i) {
                if (!bosses[i] || !animations[i] || !sprites[i])
                    continue;
                rengine::AnimationSystem::play(*animations[i], clipOf(bosses[i]->state));
                sprites[i]->visible = !(bosses[i]->state & net::BossHurt) || !blinkOff;
            }
        }

    private:
        sf::Clock _clock;

        static std::string clipOf(std::uint8_t state)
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
