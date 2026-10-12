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
            using Key = rengine::InputManager::Key;
            auto &inputManager = e.getInputManager();
            const auto &controllables = e.getRegistry().getComponents<Controllable>();
            auto &velocities = e.getRegistry().getComponents<Velocity>();

            constexpr float speed = 5.f;
            float vx = 0.f, vy = 0.f;
            if (inputManager.isKeyPressed(Key::Left))
                vx -= speed;
            if (inputManager.isKeyPressed(Key::Right))
                vx += speed;
            if (inputManager.isKeyPressed(Key::Up))
                vy -= speed;
            if (inputManager.isKeyPressed(Key::Down))
                vy += speed;

            for (std::size_t i = 0; i < controllables.size() && i < velocities.size(); ++i)
            {
                if (controllables[i] && velocities[i])
                {
                    velocities[i]->x = vx;
                    velocities[i]->y = vy;
                }
            }
        }
    };
}

#endif /* !CONTROLSYSTEM_HPP_ */
