/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** LoseWhenNoPlayersBehavior
*/

#ifndef LOSEWHENNOPLAYERSBEHAVIOR_HPP_
#define LOSEWHENNOPLAYERSBEHAVIOR_HPP_

#include <algorithm>
#include <string>
#include <nlohmann/json.hpp>
#include "Engine.hpp"
#include "ISceneBehavior.hpp"
#include "NetworkIdentity.hpp"
#include "Protocol.hpp"
#include "SceneManager.hpp"

namespace rtype {
    // { "type": "loseWhenNoPlayers", "emit": "lost" }
    // Emits the outcome once no player ship is left.
    class LoseWhenNoPlayersBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit LoseWhenNoPlayersBehavior(nlohmann::json const &params) :
            _outcome(params.value("emit", "lost"))
        {}

        void onUpdate(rengine::SceneManager &scenes, rengine::Engine &engine) override
        {
            auto const &ids = engine.getRegistry().getComponents<rengine::NetworkIdentity>();
            bool const anyPlayer = std::any_of(ids.begin(), ids.end(), [](auto const &id) {
                return id && id->type == static_cast<std::uint8_t>(net::EntityType::Player);
            });

            if (!anyPlayer && !_done) {
                _done = true;
                scenes.emit(_outcome);
            }
        }

    private:
        std::string _outcome;
        bool _done = false;
    };
}

#endif /* !LOSEWHENNOPLAYERSBEHAVIOR_HPP_ */
