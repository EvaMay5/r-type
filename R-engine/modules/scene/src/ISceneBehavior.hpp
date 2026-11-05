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

    // Per-scene logic, built from one entry of a scene's "behaviors" array.
    // It lives exactly as long as its scene is the current one.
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
