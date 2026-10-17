/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BackgroundScrollSystem
*/

#ifndef BACKGROUNDSCROLLSYSTEM_HPP_
    #define BACKGROUNDSCROLLSYSTEM_HPP_

#include <cmath>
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

                auto const textureSize = sprite->texture.get().getSize();
                if (textureSize.x == 0)
                    continue;

                scroll->offset = std::fmod(scroll->offset + scroll->speed, static_cast<float>(textureSize.x));
                if (scroll->offset < 0.f)
                    scroll->offset += static_cast<float>(textureSize.x);

                sprite->textureRect = sf::IntRect(
                    {static_cast<int>(scroll->offset), 0},
                    {static_cast<int>(textureSize.x), static_cast<int>(textureSize.y)});
            }
        }
    };
}

#endif /* !BACKGROUNDSCROLLSYSTEM_HPP_ */
