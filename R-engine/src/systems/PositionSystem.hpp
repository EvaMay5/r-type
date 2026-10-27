/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PositionSystem
*/

#ifndef POSITIONSYSTEM_HPP_
#define POSITIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Registry.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "KeepInWindow.hpp"
#include "HitBox.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "DeathEvent.hpp"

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
            auto const &killsWhenOut = e.getRegistry().getComponents<KillWhenOutOfWindow>();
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
                if (i < hitboxes.size()) {
                    auto const &keep = i < inWindows.size() ? inWindows[i] : std::nullopt;
                    auto const &kill = i < killsWhenOut.size() ? killsWhenOut[i] : std::nullopt;
                    auto const &hitbox = hitboxes[i];
                    if (!hitbox)
                        continue;
                    float width = e.getConfig().width;
                    float height = e.getConfig().height;
                    auto [sizeX, sizeY] = hitbox->getGlobalBounds().size;
                    if (transform->position.x + sizeX > width) {
                        if (keep)
                            transform->position.x = width - sizeX;
                        if (kill) {
                            e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = e.getRegistry().entityFromIndex(i)});
                            continue;
                        }
                    }
                    if (keep && transform->position.x < 0) {
                        if (keep)
                            transform->position.x = 0;
                        if (kill) {
                            e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = e.getRegistry().entityFromIndex(i)});
                            continue;
                        }
                    }
                    if (keep && transform->position.y + sizeY > height) {
                        if (keep)
                            transform->position.y = height - sizeY;
                        if (kill) {
                            e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = e.getRegistry().entityFromIndex(i)});
                            continue;
                        }
                    }
                    if (keep && transform->position.y < 0) {
                        if (keep)
                            transform->position.y = 0;
                        if (kill)
                            e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = e.getRegistry().entityFromIndex(i)});
                    }
                }
            }
        }
    };
}

#endif /* !POSITIONSYSTEM_HPP_ */
