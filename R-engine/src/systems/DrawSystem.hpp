/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** DrawSystem
*/

#ifndef DRAWSYSTEM_HPP_
#define DRAWSYSTEM_HPP_

#include "Registry.hpp"
#include "Position.hpp"
#include "Drawable.hpp"
#include <SFML/Window.hpp>
#include <SFML/Graphics.hpp>

class DrawSystem
{
public:
    DrawSystem() = default;
    ~DrawSystem() = default;

    void operator()(Registry &r, sf::RenderWindow &window) {
        auto const &positions = r.getComponents<Position>();
        auto const &drawables = r.getComponents<Drawable>();

        for (std::size_t i = 0; i < positions.size() && i < drawables.size(); ++i) {
            auto const &position = positions[i];
            auto const &drawable = drawables[i];
            if (position && drawable) {
                sf::RectangleShape shape(drawable->size);
                shape.setFillColor(drawable->color);
                shape.setPosition(position->x, position->y);
                window.draw(shape);
            }
        }
    }

protected:
private:
};

#endif /* !DRAWSYSTEM_HPP_ */
