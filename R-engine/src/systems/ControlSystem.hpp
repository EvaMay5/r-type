/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ControlSystem
*/

#ifndef CONTROLSYSTEM_HPP_
#define CONTROLSYSTEM_HPP_

#include "ISystem.hpp"
#include "Registry.hpp"
#include "Controllable.hpp"
#include "Velocity.hpp"
#include "InputManager.hpp"

namespace rengine
{
    class ControlSystem : public ISystem
    {
    public:
        ControlSystem() = default;
        ~ControlSystem() = default;

        void operator()(Engine &e) override
        {
            // using Key = rengine::InputManager::Key;
            // auto const &controllables = r.getComponents<Controllable>();
            // auto &velocities = r.getComponents<Velocity>();

            // constexpr float speed = 5.f;
            // float vx = 0.f, vy = 0.f;
            // if (input.isKeyDown(Key::Left))
            //     vx -= speed;
            // if (input.isKeyDown(Key::Right))
            //     vx += speed;
            // if (input.isKeyDown(Key::Up))
            //     vy -= speed;
            // if (input.isKeyDown(Key::Down))
            //     vy += speed;

            // for (std::size_t i = 0; i < controllables.size() && i < velocities.size(); ++i)
            // {
            //     if (controllables[i] && velocities[i])
            //     {
            //         velocities[i]->x = vx;
            //         velocities[i]->y = vy;
            //     }
            // }
        }
    };
}

#endif /* !CONTROLSYSTEM_HPP_ */
