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
#include "Interpolation.hpp"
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
            // The client has no Velocity: the direction comes from the last server move
            auto const &moves = r.getComponents<rengine::Interpolation>();
            auto &animations = r.getComponents<rengine::Animation>();

            for (std::size_t i = 0; i < ships.size() && i < moves.size() && i < animations.size(); ++i)
            {
                if (!ships[i] || !moves[i] || !animations[i])
                    continue;
                float dy = moves[i]->to.y - moves[i]->from.y;
                if (dy < 0)
                    rengine::AnimationSystem::play(*animations[i], "tiltUp");
                else if (dy > 0)
                    rengine::AnimationSystem::play(*animations[i], "tiltDown");
                else
                    rengine::AnimationSystem::play(*animations[i], "idle");
            }
        }
    };
}

#endif /* !SHIPANIMATIONSYSTEM_HPP_ */
