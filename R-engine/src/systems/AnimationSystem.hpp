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
            auto &animators = e.getRegistry().getComponents<Animator>();
            auto &spriteSheets = e.getRegistry().getComponents<SpriteSheet>();
            auto &sprites = e.getRegistry().getComponents<Sprite>();

            for (std::size_t i = 0; i < animators.size() && i < spriteSheets.size() && i < sprites.size(); ++i)
            {
                auto &animator = animators[i];
                auto &spriteSheet = spriteSheets[i];
                auto &sprite = sprites[i];
                if (!animator || !spriteSheet || !sprite)
                    continue;

                if (animator->clock.getElapsedTime().asMilliseconds() > animator->frameRate) {
                    animator->idx++;
                    if (animator->idx >= spriteSheet->cellsCount) {
                        animator->idx = 0;
                    } 
                    sprite->textureRect.position.x = animator->idx * spriteSheet->cellWidth + spriteSheet->offsetx;
                    sprite->textureRect.position.y = spriteSheet->offsety;
                    sprite->textureRect.size.x = spriteSheet->cellWidth;
                    sprite->textureRect.size.y = spriteSheet->cellHeight;
                    animator->clock.restart();
                }
            }
        }
    };
}

#endif /* !ANIMATIONSYSTEM_HPP_ */
