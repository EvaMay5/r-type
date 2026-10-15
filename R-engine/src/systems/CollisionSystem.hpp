/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** CollisionSystem
*/

#ifndef COLLISIONSYSTEM_HPP_
#define COLLISIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Transform.hpp"
#include "HitBoxCircle.hpp"
#include "HitBoxRectangle.hpp"

namespace rengine
{
    class CollisionSystem : public ISystem
    {
    public:
        CollisionSystem() = default;
        ~CollisionSystem() = default;

        void operator()(Engine &e) override
        {
            const auto &transforms = e.getRegistry().getComponents<Transform>();
            const auto &r_hitboxes = e.getRegistry().getComponents<HitBoxRectangle>();
            const auto &c_hitboxes = e.getRegistry().getComponents<HitBoxCircle>();

            for (std::size_t i = 0; i < transforms.size() && i < hitboxes.size(); ++i)
            {
                auto const &transform = transforms[i];
                auto const &c_hitbox = hitboxes[i];
                auto const &r_hitbox = hitboxes[i];
                if (!transform || !(c_hitbox || r_hitbox))
                    continue
                for (std::size_t j = i; j < transforms.size() && j < hitboxes.size(); ++i)
                {
                    
                }
            }
        }

    private:
        void check_collision()
        {

        }
    };
}

#endif /* !COLLISIONSYSTEM_HPP_ */
