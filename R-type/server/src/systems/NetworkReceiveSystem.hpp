/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkReceiveSystem (server)
*/

#ifndef NETWORKRECEIVESYSTEM_HPP_
#define NETWORKRECEIVESYSTEM_HPP_

#include <cstdint>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"

namespace rtype
{
    class NetworkReceiveSystem : public rengine::ISystem
    {
    public:
        NetworkReceiveSystem(GameServer &server) : _server(server) {}
        ~NetworkReceiveSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto &network = e.getNetworkManager();

            while (auto packet = network.pollPacket()) {
                auto type = net::decodeType(packet->data);
                if (!type)
                    continue;
                switch (*type) {
                    case net::PacketType::Connect: onConnect(packet->sender); break;
                    case net::PacketType::Input: onInput(e, packet->sender, packet->data); break;
                    case net::PacketType::Disconnect: _server.removeClient(packet->sender); break;
                    default: break;
                }
            }
            _server.removeTimedOutClients();
        }

    private:
        GameServer &_server;

        void onConnect(GameServer::Endpoint const &sender)
        {
            auto *client = _server.findClient(sender);
            if (!client)
                client = _server.addClient(sender);
            if (!client) {
                _server.sendTo(sender, net::encode(net::PacketType::ServerFull));
                return;
            }
            client->lastSeen = GameServer::Clock::now();
            _server.sendTo(sender, net::encode(net::WelcomePacket{client->shipNetId}));
        }

        void onInput(rengine::Engine &e, GameServer::Endpoint const &sender, std::span<const std::uint8_t> data)
        {
            auto *client = _server.findClient(sender);
            auto input = net::decodeInput(data);
            if (!client || !input)
                return;
            if (client->lastSequence && static_cast<std::int32_t>(input->sequence - *client->lastSequence) <= 0)
                return;
            client->lastSequence = input->sequence;
            client->lastSeen = GameServer::Clock::now();
            if (!client->ship)
                return;
            auto &inputs = e.getRegistry().getComponents<PlayerInput>();
            if (*client->ship >= inputs.size() || !inputs[*client->ship])
                return;
            // PlayerControlSystem applies one per tick, in order
            auto &state = *inputs[*client->ship];
            state.queue.emplace_back(input->sequence, input->keys);
            while (state.queue.size() > PlayerInput::MAX_QUEUED)
                state.queue.pop_front();
        }
    };
}

#endif /* !NETWORKRECEIVESYSTEM_HPP_ */
