/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** DrawSystem
*/

#ifndef DRAWSYSTEM_HPP_
#define DRAWSYSTEM_HPP_

#include <algorithm>
#include <vector>
#include "ecs/Registry.hpp"
#include "components/Position.hpp"
#include "components/Drawable.hpp"
#include "components/Sprite.hpp"
#include "resources/ResourceManager.hpp"
#include <SFML/Graphics.hpp>

// Draws the colored rectangles first, then the sprites back to front.
class DrawSystem
{
public:
    DrawSystem() = default;
    ~DrawSystem() = default;

    void operator()(Registry &r, rengine::ResourceManager &resources, sf::RenderTarget &target) {
        auto const &positions = r.getComponents<Position>();
        auto const &drawables = r.getComponents<Drawable>();
        auto const &sprites = r.getComponents<Sprite>();

        for (std::size_t i = 0; i < positions.size() && i < drawables.size(); ++i) {
            auto const &position = positions[i];
            auto const &drawable = drawables[i];
            if (position && drawable) {
                sf::RectangleShape shape(drawable->size);
                shape.setFillColor(drawable->color);
                shape.setPosition({position->x, position->y});
                target.draw(shape);
            }
        }

        std::vector<std::size_t> order;
        for (std::size_t i = 0; i < positions.size() && i < sprites.size(); ++i) {
            if (positions[i] && sprites[i]) {
                order.push_back(i);
            }
        }
        std::stable_sort(order.begin(), order.end(), [&sprites](std::size_t a, std::size_t b) {
            return sprites[a]->z < sprites[b]->z;
        });
        for (std::size_t i : order) {
            sf::Sprite sprite(resources.getTexture(sprites[i]->texture));
            sprite.setScale(sprites[i]->scale);
            sprite.setPosition({positions[i]->x, positions[i]->y});
            target.draw(sprite);
        }
    }

protected:
private:
};

#endif /* !DRAWSYSTEM_HPP_ */
