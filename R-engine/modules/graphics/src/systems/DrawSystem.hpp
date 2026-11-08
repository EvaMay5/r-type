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
#include "Text.hpp"

namespace rengine {
    class DrawSystem : public ISystem
    {
    public:
        DrawSystem() = default;
        ~DrawSystem() = default;

        void operator()(Engine &e) override
        {
            auto const &transforms = e.getRegistry().getComponents<Transform>();
            auto const &sprites = e.getRegistry().getComponents<Sprite>();
            auto const &texts = e.getRegistry().getComponents<Text>();
            auto &graphics = e.getModule<GraphicsManager>();

            for (std::size_t i = 0;
                 i < transforms.size() && (i < sprites.size() || i < texts.size()); ++i) {
                auto const &transform = transforms[i];
                if (transform && i < sprites.size() && sprites[i] && sprites[i]->visible) {
                    auto const &sprite = sprites[i];
                    SpriteDrawCommand cmd(sprite->texture, sprite->textureRect,
                                          {transform->position.x, transform->position.y},
                                          sf::degrees(transform->rotation),
                                          {transform->scale.x, transform->scale.y});
                    cmd.zIndex = sprite->zIndex;
                    graphics.draw(cmd);
                }
                if (transform && i < texts.size() && texts[i] && texts[i]->visible) {
                    auto const &text = texts[i];
                    TextDrawCommand cmd(text->font, text->str,
                                        {transform->position.x, transform->position.y}, text->size);
                    cmd.zIndex = text->zIndex;
                    cmd.centered = text->centered;
                    cmd.color = text->color;
                    graphics.draw(cmd);
                }
            }
        }
    };
}

#endif /* !DRAWSYSTEM_HPP_ */
