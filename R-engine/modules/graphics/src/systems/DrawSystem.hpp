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
#include <SFML/Graphics.hpp>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Transform.hpp"
#include "Sprite.hpp"
#include "GraphicsManager.hpp"

namespace rengine
{
    class DrawSystem : public ISystem
    {
    public:
        DrawSystem() = default;
        ~DrawSystem() = default;

        void operator()(Engine &e) override
        {
            auto const &transforms = e.getRegistry().getComponents<Transform>();
            auto const &sprites = e.getRegistry().getComponents<Sprite>();
            auto &graphics = e.getModule<GraphicsManager>();

            for (std::size_t i = 0; i < transforms.size() && i < sprites.size(); ++i)
            {
                auto const &transform = transforms[i];
                auto const &sprite = sprites[i];
                if (transform && sprite && sprite->visible)
                {
                    DrawCommand cmd {
                        .texture = sprite->texture,
                        .textureRect = sprite->textureRect,
                        .position = {transform->position.x, transform->position.y},
                        .rotation = sf::degrees(transform->rotation),
                        .scale = {transform->scale.x, transform->scale.y},
                        .zIndex = sprite->zIndex,
                    };
                    graphics.draw(cmd);
                }
            }
        }
    };
}

#endif /* !DRAWSYSTEM_HPP_ */
