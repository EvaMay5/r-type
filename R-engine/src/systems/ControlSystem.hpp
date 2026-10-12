/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ControlSystem
*/

#ifndef CONTROLSYSTEM_HPP_
#define CONTROLSYSTEM_HPP_

#include "ecs/Registry.hpp"
#include "components/Controllable.hpp"
#include "components/Velocity.hpp"
#include "input/InputManager.hpp"

class ControlSystem
{
public:
    ControlSystem() = default;
    ~ControlSystem() = default;

    void operator()(Registry &r, rengine::InputManager const &input) {
        using Key = rengine::InputManager::Key;
        auto const &controllables = r.getComponents<Controllable>();
        auto &velocities = r.getComponents<Velocity>();

        constexpr float speed = 5.f;
        float vx = 0.f, vy = 0.f;
        if (input.isKeyDown(Key::Left))  vx -= speed;
        if (input.isKeyDown(Key::Right)) vx += speed;
        if (input.isKeyDown(Key::Up))    vy -= speed;
        if (input.isKeyDown(Key::Down))  vy += speed;

        for (std::size_t i = 0; i < controllables.size() && i < velocities.size(); ++i) {
            if (controllables[i] && velocities[i]) {
                velocities[i]->x = vx;
                velocities[i]->y = vy;
            }
        }
    }

protected:
private:
};

#endif /* !CONTROLSYSTEM_HPP_ */
