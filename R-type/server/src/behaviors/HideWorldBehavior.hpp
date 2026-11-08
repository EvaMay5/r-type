/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** HideWorldBehavior
*/

#ifndef HIDEWORLDBEHAVIOR_HPP_
#define HIDEWORLDBEHAVIOR_HPP_

#include "GameServer.hpp"
#include "ISceneBehavior.hpp"

namespace rtype {
    class HideWorldBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit HideWorldBehavior(GameServer &server) :
            _server(server)
        {}

        void onEnter(rengine::SceneManager &, rengine::Engine &) override
        {
            _server.setWorldHidden(true);
        }
        void onExit(rengine::SceneManager &, rengine::Engine &) override
        {
            _server.setWorldHidden(false);
        }

    private:
        GameServer &_server;
    };
}

#endif /* !HIDEWORLDBEHAVIOR_HPP_ */
