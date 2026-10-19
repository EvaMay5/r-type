/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputSendSystem
*/

#ifndef INPUTSENDSYSTEM_HPP_
#define INPUTSENDSYSTEM_HPP_

#include <cstdint>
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

            if (!_client.isConnected()) {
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
            network.send(net::encode(net::InputPacket{_client.nextInputSequence(), keys}));
        }

    private:
        GameClient &_client;
    };
}

#endif /* !INPUTSENDSYSTEM_HPP_ */
