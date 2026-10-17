/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BackgroundScrollSystem
*/

#ifndef BACKGROUNDSCROLLSYSTEM_HPP_
    #define BACKGROUNDSCROLLSYSTEM_HPP_

#include "ISystem.hpp"
#include "Registry.hpp"
#include "ScrollingBackground.hpp"
#include "Sprite.hpp"

namespace rengine
{
    class BackgroundScrollSystem : public ISystem
    {
    public:
        BackgroundScrollSystem() = default;
        ~BackgroundScrollSystem() = default;

        void operator()(Engine &e) override
        {
            auto &scrolls = e.getRegistry().getComponents<ScrollingBackground>();
            auto &sprites = e.getRegistry().getComponents<Sprite>();

            for (std::size_t i = 0; i < scrolls.size() && i < sprites.size(); ++i)
            {
                auto &scroll = scrolls[i];
                auto &sprite = sprites[i];

                if (!scroll || !sprite)
                    continue;

                int width = sprite->texture.get().getSize().x;
                int height = sprite->texture.get().getSize().y;
                if (!sprite->textureRect) {
                    sprite->textureRect = sf::IntRect({0, 0}, {width, height});
                }
                if (scroll->clock.getElapsedTime().asMilliseconds() >= scroll->frameDuration) {
                    sprite->textureRect->position.x++;
                    scroll->clock.restart();
                }
                if (sprite->textureRect->position.x >= width) {
                    sprite->textureRect->position.x = 0;
                }
            }
        }
    };
}

#endif /* !BACKGROUNDSCROLLSYSTEM_HPP_ */
