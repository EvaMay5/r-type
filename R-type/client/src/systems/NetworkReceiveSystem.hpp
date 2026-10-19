/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkReceiveSystem (client)
*/

#ifndef NETWORKRECEIVESYSTEM_HPP_
#define NETWORKRECEIVESYSTEM_HPP_

#include <iostream>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameClient.hpp"
#include "Protocol.hpp"

namespace rtype
{
    class NetworkReceiveSystem : public rengine::ISystem
    {
    public:
        NetworkReceiveSystem(GameClient &client) : _client(client) {}
        ~NetworkReceiveSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto &network = e.getNetworkManager();

            while (auto packet = network.pollPacket()) {
                auto type = net::decodeType(packet->data);
                if (!type)
                    continue;
                switch (*type) {
                    case net::PacketType::Welcome:
                        if (auto welcome = net::decodeWelcome(packet->data))
                            _client.onWelcome(welcome->playerNetId);
                        break;
                    case net::PacketType::Snapshot:
                        if (!_client.isConnected())
                            break;
                        if (auto snapshot = net::decodeSnapshot(packet->data)) {
                            _client.touch();
                            _client.applySnapshot(*snapshot);
                        }
                        break;
                    case net::PacketType::ServerFull:
                        std::cerr << "[Client] server is full" << std::endl;
                        e.quit();
                        return;
                    default:
                        break;
                }
            }
            if (_client.hasTimedOut()) {
                std::cerr << "[Client] lost connection to the server, reconnecting..." << std::endl;
                _client.resetConnection();
            }
        }

    private:
        GameClient &_client;
    };
}

#endif /* !NETWORKRECEIVESYSTEM_HPP_ */
