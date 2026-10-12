/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PositionSystem
*/

#ifndef POSITIONSYSTEM_HPP_
#define POSITIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Registry.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace rengine
{
    class PositionSystem : public ISystem
    {
    public:
        PositionSystem() = default;
        ~PositionSystem() = default;

        void operator()(Engine &e) override
        {
            auto &transforms = e.getRegistry().getComponents<Transform>();
            auto const &velocities = e.getRegistry().getComponents<Velocity>();

            for (std::size_t i = 0; i < transforms.size() && i < velocities.size(); ++i)
            {
                auto &transform = transforms[i];
                auto const &velocity = velocities[i];
                if (transform && velocity)
                {
                    transform->position.x += velocity->x;
                    transform->position.y += velocity->y;
                }
            }
        }
    };
}

#endif /* !POSITIONSYSTEM_HPP_ */
