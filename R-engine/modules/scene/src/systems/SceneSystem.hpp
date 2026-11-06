/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SceneSystem
*/

#ifndef SCENESYSTEM_HPP_
#define SCENESYSTEM_HPP_

#include "ISystem.hpp"
#include "SceneManager.hpp"

namespace rengine {
    class SceneSystem : public ISystem
    {
    public:
        explicit SceneSystem(SceneManager &scenes) :
            _scenes(scenes)
        {}

        void operator()(Engine &) override { _scenes.update(); }

    private:
        SceneManager &_scenes;
    };
}

#endif /* !SCENESYSTEM_HPP_ */
