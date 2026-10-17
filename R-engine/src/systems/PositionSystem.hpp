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
#include "KeepInWindow.hpp"
#include "HitBox.hpp"

#include <iostream>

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
            auto const &inWindows = e.getRegistry().getComponents<KeepInWindow>();
            auto const &hitboxes = e.getRegistry().getComponents<HitBox>();

            for (std::size_t i = 0; i < transforms.size() && i < velocities.size(); ++i)
            {
                auto &transform = transforms[i];
                auto const &velocity = velocities[i];
                if (transform && velocity)
                {
                    transform->position.x += velocity->x;
                    transform->position.y += velocity->y;
                }
                if (i < inWindows.size() && i < hitboxes.size()) {
                    auto const &inWindow = inWindows[i];
                    auto const &hitbox = hitboxes[i];
                    if (!hitbox)
                        continue;
                    auto [width, height] = e.getGraphicsManager().window().getSize();
                    auto [sizeX, sizeY] = hitbox->getGlobalBounds().size;
                    if (inWindow && transform->position.x + sizeX > width)
                        transform->position.x = width - sizeX;
                    if (inWindow && transform->position.x < 0)
                        transform->position.x = 0;
                    if (inWindow && transform->position.y + sizeY > height)
                        transform->position.y = height - sizeY;
                    if (inWindow && transform->position.y < 0)
                        transform->position.y = 0;
                }
            }
        }
    };
}

#endif /* !POSITIONSYSTEM_HPP_ */
