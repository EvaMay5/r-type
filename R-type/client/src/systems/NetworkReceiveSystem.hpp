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
#include "NetworkManager.hpp"

namespace rtype {
    class NetworkReceiveSystem : public rengine::ISystem
    {
    public:
        NetworkReceiveSystem(GameClient &client) :
            _client(client)
        {}
        ~NetworkReceiveSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto &network = e.getModule<rengine::NetworkManager>();

            while (auto packet = network.pollPacket()) {
                if (packet->sender != network.remoteEndpoint())
                    continue;
                auto type = net::decodeType(packet->data);
                if (!type)
                    continue;
                if (_client.isConnected())
                    _client.touch();
                switch (*type) {
                case net::PacketType::Welcome:
                    if (auto welcome = net::decodeWelcome(packet->data))
                        _client.onWelcome(welcome->clientId);
                    break;
                case net::PacketType::Snapshot:
                    if (!_client.isConnected())
                        break;
                    if (auto snapshot = net::decodeSnapshot(packet->data))
                        _client.applySnapshot(*snapshot);
                    break;
                case net::PacketType::RoomList:
                    if (auto list = net::decodeRoomList(packet->data))
                        _client.onRoomList(*list);
                    break;
                case net::PacketType::RoomState:
                    if (auto state = net::decodeRoomState(packet->data))
                        _client.onRoomState(*state);
                    break;
                case net::PacketType::RoomError:
                    if (auto error = net::decodeRoomError(packet->data))
                        _client.onRoomError(*error);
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
