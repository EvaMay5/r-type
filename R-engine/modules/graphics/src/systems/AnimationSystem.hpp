/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** AnimationSystem.hpp
*/

#ifndef ANIMATIONSYSTEM_HPP_
#define ANIMATIONSYSTEM_HPP_

#include <string>
#include <vector>
#include <SFML/System/Time.hpp>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Animation.hpp"
#include "AnimationFinished.hpp"
#include "Sprite.hpp"

namespace rengine {
    class AnimationSystem : public ISystem
    {
    public:
        AnimationSystem() = default;
        ~AnimationSystem() = default;

        static void play(Animation &anim, std::string const &clip, bool restart = false)
        {
            if (anim.current == clip && !restart) {
                return;
            }
            anim.current = clip;
            anim.frame = 0;
            anim.finished = false;
            anim.clock.restart();
        }

        void operator()(Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &sprites = r.getComponents<Sprite>();
            auto &animations = r.getComponents<Animation>();
            std::vector<AnimationFinished> finished;

            for (std::size_t i = 0; i < animations.size() && i < sprites.size(); ++i) {
                auto &anim = animations[i];
                auto &sprite = sprites[i];
                if (!anim || !sprite || !anim->set)
                    continue;
                auto it = anim->set->find(anim->current);
                if (it == anim->set->end() || it->second.frames.empty())
                    continue;
                auto const &clip = it->second;

                if (!anim->finished && clip.frameDuration > 0) {
                    std::size_t const count = clip.frames.size();
                    auto const elapsed =
                        anim->clock.getElapsedTime().asMilliseconds() / clip.frameDuration;
                    if (clip.loop) {
                        anim->frame = elapsed % count;
                    } else if (elapsed >= count) {
                        anim->frame = count - 1;
                        anim->finished = true;
                        finished.push_back({r.entityFromIndex(i), anim->current});
                    } else {
                        anim->frame = elapsed;
                    }
                }
                if (anim->frame >= clip.frames.size())
                    anim->frame = 0;
                if (clip.texture)
                    sprite->texture = *clip.texture;
                sprite->textureRect = clip.frames[anim->frame];
            }
            for (auto const &event : finished) {
                e.getEventBus().publish(event);
            }
        }
    };
}

#endif /* !ANIMATIONSYSTEM_HPP_ */
