/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PositionSystem
*/

#ifndef POSITIONSYSTEM_HPP_
#define POSITIONSYSTEM_HPP_

#include "ecs/Registry.hpp"
#include "components/Position.hpp"
#include "components/Velocity.hpp"

class PositionSystem
{
public:
    PositionSystem() = default;
    ~PositionSystem() = default;

    void operator()(Registry &r) {
        auto &positions = r.getComponents<Position>();
        auto const &velocities = r.getComponents<Velocity>();

        for (std::size_t i = 0; i < positions.size() && i < velocities.size(); ++i) {
            auto &position = positions[i];
            auto const &velocity = velocities[i];
            if (position && velocity) {
                position->x += velocity->x;
                position->y += velocity->y;
            }
        }
    }

protected:
private:
};

#endif /* !POSITIONSYSTEM_HPP_ */
