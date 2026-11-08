/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputSendSystem
*/

#ifndef INPUTSENDSYSTEM_HPP_
#define INPUTSENDSYSTEM_HPP_

#include <algorithm>
#include <cstdint>
#include <SFML/System/Clock.hpp>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameClient.hpp"
#include "Protocol.hpp"
#include "InputManager.hpp"
#include "NetworkManager.hpp"

namespace rtype {
    class InputSendSystem : public rengine::ISystem
    {
    public:
        InputSendSystem(GameClient &client) :
            _client(client)
        {}
        ~InputSendSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            using Key = rengine::InputManager::Key;
            auto &network = e.getModule<rengine::NetworkManager>();
            auto const &input = e.getModule<rengine::InputManager>();

            float const elapsed = _clock.restart().asSeconds();

            if (!_client.isConnected()) {
                _accumulator = 0.f;
                if (_client.shouldSendConnect())
                    network.send(net::encode(net::PacketType::Connect));
                return;
            }
            if (!_client.isPlaying()) {
                _accumulator = 0.f;
                return;
            }
            std::uint8_t keys = 0;
            if (input.isKeyDown(Key::Up))
                keys |= net::Up;
            if (input.isKeyDown(Key::Down))
                keys |= net::Down;
            if (input.isKeyDown(Key::Left))
                keys |= net::Left;
            if (input.isKeyDown(Key::Right))
                keys |= net::Right;
            if (input.isKeyDown(Key::Space))
                keys |= net::Shoot;
            _accumulator = std::min(_accumulator + elapsed, MAX_CATCH_UP);
            while (_accumulator >= TICK) {
                _accumulator -= TICK;
                auto const sequence = _client.nextInputSequence();
                network.send(net::encode(net::InputPacket{sequence, keys}));
                _client.predict(sequence, keys);
            }
        }

    private:
        static constexpr float TICK = 1.f / net::TICK_RATE;
        static constexpr float MAX_CATCH_UP = 5 * TICK;

        GameClient &_client;
        sf::Clock _clock;
        float _accumulator = 0.f;
    };
}

#endif /* !INPUTSENDSYSTEM_HPP_ */
