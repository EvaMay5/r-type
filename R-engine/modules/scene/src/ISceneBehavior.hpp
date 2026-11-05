/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ISceneBehavior
*/

#ifndef ISCENEBEHAVIOR_HPP_
#define ISCENEBEHAVIOR_HPP_

namespace rengine {
    class Engine;
    class SceneManager;

    class ISceneBehavior
    {
    public:
        virtual ~ISceneBehavior() = default;

        virtual void onEnter(SceneManager &, Engine &) {}
        virtual void onUpdate(SceneManager &, Engine &) {}
        virtual void onExit(SceneManager &, Engine &) {}
    };
}

#endif /* !ISCENEBEHAVIOR_HPP_ */
