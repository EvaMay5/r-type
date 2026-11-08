/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** StateAnimationSystem
*/

#ifndef STATEANIMATIONSYSTEM_HPP_
#define STATEANIMATIONSYSTEM_HPP_

#include <algorithm>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Animation.hpp"
#include "AnimationSystem.hpp"
#include "StateAnimation.hpp"

namespace rtype {
    // Switches the Animation of each StateAnimation entity to the clip of its replicated state.
    class StateAnimationSystem : public rengine::ISystem
    {
    public:
        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &states = r.getComponents<StateAnimation>();
            auto &animations = r.getComponents<rengine::Animation>();

            for (std::size_t i = 0; i < states.size() && i < animations.size(); ++i) {
                if (!states[i] || !animations[i] || !states[i]->clips || states[i]->clips->empty())
                    continue;
                auto const &clips = *states[i]->clips;
                std::size_t const index = std::min<std::size_t>(states[i]->state, clips.size() - 1);
                rengine::AnimationSystem::play(*animations[i], clips[index]);
            }
        }
    };
}

#endif /* !STATEANIMATIONSYSTEM_HPP_ */
