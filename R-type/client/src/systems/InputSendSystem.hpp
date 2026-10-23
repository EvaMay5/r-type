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
#include "InputManager.hpp"
#include "Client.hpp"
#include "Protocol.hpp"

namespace rtype
{
    class InputSendSystem : public rengine::ISystem
    {
    public:
        InputSendSystem(Client &client) : _client(client) {}
        ~InputSendSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            using Key = rengine::InputManager::Key;
            auto const &input = e.getModule<rengine::InputManager>();

            if (!_client.canSendInput())
                return;
            std::uint8_t keys = 0;
            if (input.isKeyDown(Key::Up)) keys |= rtnp::Buttons::UP;
            if (input.isKeyDown(Key::Down)) keys |= rtnp::Buttons::DOWN;
            if (input.isKeyDown(Key::Left)) keys |= rtnp::Buttons::LEFT;
            if (input.isKeyDown(Key::Right)) keys |= rtnp::Buttons::RIGHT;
            if (input.isKeyDown(Key::Space)) keys |= rtnp::Buttons::FIRE;
            if (input.isKeyDown(Key::LShift)) keys |= rtnp::Buttons::FORCE;
            _client.sendInput(keys);
        }

    private:
        Client &_client;
    };
}

#endif /* !INPUTSENDSYSTEM_HPP_ */
