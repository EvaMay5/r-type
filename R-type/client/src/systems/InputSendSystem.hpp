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

namespace rtype
{
    class InputSendSystem : public rengine::ISystem
    {
    public:
        InputSendSystem(GameClient &client) : _client(client) {}
        ~InputSendSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            using Key = rengine::InputManager::Key;
            auto &network = e.getNetworkManager();
            auto const &input = e.getInputManager();

            float const elapsed = _clock.restart().asSeconds();

            if (!_client.isConnected()) {
                _accumulator = 0.f;
                if (_client.shouldSendConnect())
                    network.send(net::encode(net::PacketType::Connect));
                return;
            }
            std::uint8_t keys = 0;
            if (input.isKeyDown(Key::Up)) keys |= net::Up;
            if (input.isKeyDown(Key::Down)) keys |= net::Down;
            if (input.isKeyDown(Key::Left)) keys |= net::Left;
            if (input.isKeyDown(Key::Right)) keys |= net::Right;
            if (input.isKeyDown(Key::Space)) keys |= net::Shoot;
            // One input per server tick, whatever the frame rate: the server applies
            // them one per tick, so the prediction moves the ship exactly as it will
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
        static constexpr float MAX_CATCH_UP = 5 * TICK; // after a freeze, don't burst inputs

        GameClient &_client;
        sf::Clock _clock;
        float _accumulator = 0.f;
    };
}

#endif /* !INPUTSENDSYSTEM_HPP_ */
