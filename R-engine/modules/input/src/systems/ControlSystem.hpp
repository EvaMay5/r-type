/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ControlSystem
*/

#ifndef CONTROLSYSTEM_HPP_
#define CONTROLSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Controllable.hpp"
#include "Velocity.hpp"
#include "InputManager.hpp"

namespace rengine {
    class ControlSystem : public ISystem
    {
    public:
        ControlSystem() = default;
        ~ControlSystem() = default;

        void operator()(Engine &e) override
        {
            using Key = rengine::InputManager::Key;
            auto &inputManager = e.getModule<InputManager>();
            const auto &controllables = e.getRegistry().getComponents<Controllable>();
            auto &velocities = e.getRegistry().getComponents<Velocity>();

            int vx = 0, vy = 0;
            if (inputManager.isKeyDown(Key::Left))
                vx = -1;
            if (inputManager.isKeyDown(Key::Right))
                vx = 1;
            if (inputManager.isKeyDown(Key::Up))
                vy = -1;
            if (inputManager.isKeyDown(Key::Down))
                vy = 1;

            for (std::size_t i = 0; i < controllables.size() && i < velocities.size(); ++i) {
                if (controllables[i] && velocities[i]) {
                    velocities[i]->x = vx * controllables[i]->speed;
                    velocities[i]->y = vy * controllables[i]->speed;
                }
            }
        }
    };
}

#endif /* !CONTROLSYSTEM_HPP_ */
