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
#include "Registry.hpp"
#include "Transform.hpp"
#include "Sprite.hpp"
#include "ResourceManager.hpp"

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

            for (std::size_t i = 0; i < transforms.size() && i < sprites.size(); ++i)
            {
                auto const &transform = transforms[i];
                auto const &sprite = sprites[i];
                if (transform && sprite)
                {
                    DrawCommand cmd {
                        .texture = std::cref(*sprite->texture),
                        .textureRect = sprite->textureRect,
                        .position = transform->position,
                        .rotation = transform->rotation,
                        .scale = transform->scale,
                        .zIndex = sprite->zIndex,
                    };
                    e.getGraphicsManager().draw(cmd);
                }
            }
        }
    };
}

#endif /* !DRAWSYSTEM_HPP_ */
