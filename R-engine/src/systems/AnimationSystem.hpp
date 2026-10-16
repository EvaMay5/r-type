/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** AnimationSystem.hpp
*/


#ifndef ANIMATIONSYSTEM_HPP_
#define ANIMATIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Animator.hpp"
#include "SpriteSheet.hpp"
#include "Sprite.hpp"

namespace rengine
{
    class AnimationSystem : public ISystem
    {
    public:
        AnimationSystem() = default;
        ~AnimationSystem() = default;

        void operator()(Engine &e) override
        {
            auto &sprites = e.getRegistry().getComponents<Sprite>();
            auto &spriteSheets = e.getRegistry().getComponents<SpriteSheet>();
            auto &animators = e.getRegistry().getComponents<Animator>();

            for (std::size_t i = 0; i < animators.size() && i < spriteSheets.size() && i < sprites.size(); ++i)
            {
                auto &sprite = sprites[i];
                auto &spriteSheet = spriteSheets[i];
                auto &animator = animators[i];
                if (!sprite || !spriteSheet || !animator)
                    continue;

                if (!sprite->textureRect.has_value()) {
                    sprite->textureRect = sf::IntRect();
                }

                if (animator->clock.getElapsedTime().asMilliseconds() > animator->frameRate) {
                    animator->idx++;
                    if (animator->idx >= spriteSheet->cellsCount) {
                        animator->idx = 0;
                    }
                    sprite->textureRect->position.x = animator->idx * spriteSheet->cellWidth + spriteSheet->offsetX;
                    sprite->textureRect->position.y = spriteSheet->offsetY;
                    sprite->textureRect->size.x = spriteSheet->cellWidth;
                    sprite->textureRect->size.y = spriteSheet->cellHeight;
                    animator->clock.restart();
                }
            }
        }
    };
}

#endif /* !ANIMATIONSYSTEM_HPP_ */
