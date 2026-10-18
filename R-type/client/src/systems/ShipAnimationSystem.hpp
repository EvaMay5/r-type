/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipAnimationSystem.hpp
*/

#ifndef SHIPANIMATIONSYSTEM_HPP_
#define SHIPANIMATIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Animation.hpp"
#include "AnimationSystem.hpp"
#include "PlayerShip.hpp"

namespace rtype
{
    class ShipAnimationSystem : public rengine::ISystem
    {
    public:
        ShipAnimationSystem() = default;
        ~ShipAnimationSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &ships = r.getComponents<PlayerShip>();
            auto &animations = r.getComponents<rengine::Animation>();

            for (std::size_t i = 0; i < ships.size() && i < animations.size(); ++i)
            {
                if (!ships[i] || !animations[i])
                    continue;
                if (ships[i]->verticalSpeed < 0)
                    rengine::AnimationSystem::play(*animations[i], "tiltUp");
                else if (ships[i]->verticalSpeed > 0)
                    rengine::AnimationSystem::play(*animations[i], "tiltDown");
                else
                    rengine::AnimationSystem::play(*animations[i], "idle");
            }
        }
    };
}

#endif /* !SHIPANIMATIONSYSTEM_HPP_ */
