/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ReturnToLobbyBehavior
*/

#ifndef RETURNTOLOBBYBEHAVIOR_HPP_
#define RETURNTOLOBBYBEHAVIOR_HPP_

#include <cstdint>
#include "ISceneBehavior.hpp"
#include "Lobby.hpp"

namespace rtype {
    class ReturnToLobbyBehavior : public rengine::ISceneBehavior
    {
    public:
        ReturnToLobbyBehavior(Lobby &lobby, std::uint16_t roomId) :
            _lobby(lobby),
            _roomId(roomId)
        {}

        void onEnter(rengine::SceneManager &, rengine::Engine &) override
        {
            _lobby.endGame(_roomId);
        }

    private:
        Lobby &_lobby;
        std::uint16_t _roomId;
    };
}

#endif /* !RETURNTOLOBBYBEHAVIOR_HPP_ */
