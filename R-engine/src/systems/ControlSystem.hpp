/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ControlSystem
*/

#ifndef CONTROLSYSTEM_HPP_
#define CONTROLSYSTEM_HPP_

#include "Registry.hpp"
#include "Controllable.hpp"
#include "Velocity.hpp"
#include <SFML/Window.hpp>

class ControlSystem
{
public:
    ControlSystem() = default;
    ~ControlSystem() = default;

    void operator()(Registry &r) {
        auto const &controllables = r.getComponents<Controllable>();
        auto &velocities = r.getComponents<Velocity>();

        constexpr float speed = 5.f;
        float vx = 0.f, vy = 0.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))  vx -= speed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) vx += speed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))    vy -= speed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))  vy += speed;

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
