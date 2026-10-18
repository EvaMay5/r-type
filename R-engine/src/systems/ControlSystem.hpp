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
#include "ActionState.hpp"
#include "Controllable.hpp"
#include "Velocity.hpp"

namespace rengine
{
    // Turns the movement actions of each Controllable entity into a velocity.
    // Works the same for a local player and for a remote one (server side).
    class ControlSystem : public ISystem
    {
    public:
        ControlSystem() = default;
        ~ControlSystem() = default;

        void operator()(Engine &e) override
        {
            auto const &controllables = e.getRegistry().getComponents<Controllable>();
            auto const &actions = e.getRegistry().getComponents<ActionState>();
            auto &velocities = e.getRegistry().getComponents<Velocity>();

            for (std::size_t i = 0; i < controllables.size() && i < actions.size() && i < velocities.size(); ++i)
            {
                if (!controllables[i] || !actions[i] || !velocities[i])
                    continue;
                int vx = 0, vy = 0;
                if (actions[i]->isDown(actions::Left)) vx -= 1;
                if (actions[i]->isDown(actions::Right)) vx += 1;
                if (actions[i]->isDown(actions::Up)) vy -= 1;
                if (actions[i]->isDown(actions::Down)) vy += 1;
                velocities[i]->x = vx * controllables[i]->speed;
                velocities[i]->y = vy * controllables[i]->speed;
            }
        }
    };
}

#endif /* !CONTROLSYSTEM_HPP_ */
