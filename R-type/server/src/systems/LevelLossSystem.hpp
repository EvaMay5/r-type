/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** LevelLossSystem
*/

#ifndef LEVELLOSSSYSTEM_HPP_
    #define LEVELLOSSSYSTEM_HPP_

    #include <iostream>
    #include "ISystem.hpp"
    #include "Engine.hpp"
    #include "NetworkIdentity.hpp"
    #include "LevelLost.hpp"
    #include "Protocol.hpp"

namespace rtype
{
    class LevelLossSystem : public rengine::ISystem
    {
    public:
        LevelLossSystem() : _hasPlayer(false) {};
        ~LevelLossSystem() = default;

        void operator()(rengine::Engine &e) override {
            auto const &ids = e.getRegistry().getComponents<rengine::NetworkIdentity>();

            for (int i = 0; i < ids.size(); ++i) {
                const auto &id = ids[i];

                if (id && ids[i]->type == static_cast<std::uint8_t>(net::EntityType::Player)) {
                    if (!_hasPlayer)
                        _hasPlayer = true;
                    return;
                }
            }
            if (_hasPlayer) {
                _hasPlayer = false;
                e.getEventBus().publish<rengine::LevelLost>(rengine::LevelLost{});
            }
        };
    private:
        bool _hasPlayer;
    };
}

#endif /* !LEVELLOSSSYSTEM_HPP_ */
