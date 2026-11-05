/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ReturnToLobbyBehavior
*/

#ifndef RETURNTOLOBBYBEHAVIOR_HPP_
#define RETURNTOLOBBYBEHAVIOR_HPP_

#include "ISceneBehavior.hpp"
#include "Lobby.hpp"

namespace rtype {
    // { "type": "returnToLobby" }
    // Ends the rooms' games when the scene is entered: ships removed, players back to "not ready".
    class ReturnToLobbyBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit ReturnToLobbyBehavior(Lobby &lobby) :
            _lobby(lobby)
        {}

        void onEnter(rengine::SceneManager &, rengine::Engine &) override { _lobby.endAllGames(); }

    private:
        Lobby &_lobby;
    };
}

#endif /* !RETURNTOLOBBYBEHAVIOR_HPP_ */
