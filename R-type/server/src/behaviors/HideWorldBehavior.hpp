/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** HideWorldBehavior
*/

#ifndef HIDEWORLDBEHAVIOR_HPP_
#define HIDEWORLDBEHAVIOR_HPP_

#include "ISceneBehavior.hpp"
#include "World.hpp"

namespace rtype {
    class HideWorldBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit HideWorldBehavior(World &world) :
            _world(world)
        {}

        void onEnter(rengine::SceneManager &, rengine::Engine &) override
        {
            _world.setWorldHidden(true);
        }
        void onExit(rengine::SceneManager &, rengine::Engine &) override
        {
            _world.setWorldHidden(false);
        }

    private:
        World &_world;
    };
}

#endif /* !HIDEWORLDBEHAVIOR_HPP_ */
