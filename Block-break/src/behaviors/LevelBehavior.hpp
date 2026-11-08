/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** LevelBehavior
*/

#ifndef BLOCKBREAK_LEVELBEHAVIOR_HPP_
#define BLOCKBREAK_LEVELBEHAVIOR_HPP_

#include "Engine.hpp"
#include "ISceneBehavior.hpp"
#include "SceneManager.hpp"
#include "Brick.hpp"
#include "Session.hpp"

namespace blockbreak {
    // Ends the level: emits "cleared" when no brick is left, "lost" when no life is left.
    class LevelBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit LevelBehavior(Session const &session) :
            _session(session)
        {}

        void onUpdate(rengine::SceneManager &scenes, rengine::Engine &engine) override
        {
            if (_session.lives <= 0)
                scenes.emit("lost");
            else if (!anyBrickLeft(engine))
                scenes.emit("cleared");
        }

    private:
        Session const &_session;

        static bool anyBrickLeft(rengine::Engine &engine)
        {
            for (auto const &brick : engine.getRegistry().getComponents<Brick>())
                if (brick)
                    return true;
            return false;
        }
    };
}

#endif /* !BLOCKBREAK_LEVELBEHAVIOR_HPP_ */
