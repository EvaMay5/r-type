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
#include "Lobby.hpp"
#include "NetworkManager.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"

namespace rtype {
    class NetworkReceiveSystem : public rengine::ISystem
    {
    public:
        NetworkReceiveSystem(GameServer &server, Lobby &lobby) :
            _server(server),
            _lobby(lobby)
        {}
        ~NetworkReceiveSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto &network = e.getModule<rengine::NetworkManager>();

            while (auto packet = network.pollPacket()) {
                auto type = net::decodeType(packet->data);
                if (!type)
                    continue;
                if (*type == net::PacketType::Connect) {
                    onConnect(packet->sender);
                    continue;
                }
                auto client = _server.findClient(packet->sender);
                if (!client)
                    continue;
                client->get().lastSeen = GameServer::Clock::now();
                onPacket(e, client->get(), *type, packet->data);
            }
            _server.removeTimedOutClients();
        }

    private:
        GameServer &_server;
        Lobby &_lobby;

        void onPacket(rengine::Engine &e, GameServer::Client &client, net::PacketType type,
                      std::span<const std::uint8_t> data)
        {
            switch (type) {
            case net::PacketType::Input:
                onInput(e, client.endpoint, data);
                break;
            case net::PacketType::Disconnect:
                _lobby.leaveRoom(client);
                _server.removeClient(client.endpoint);
                break;
            case net::PacketType::RoomListRequest:
                _lobby.sendRoomList(client);
                break;
            case net::PacketType::RoomCreate:
                if (auto request = net::decodeRoomCreate(data))
                    _lobby.createRoom(client, *request);
                break;
            case net::PacketType::RoomJoin:
                if (auto request = net::decodeRoomJoin(data))
                    _lobby.joinRoom(client, *request);
                break;
            case net::PacketType::RoomLeave:
                _lobby.leaveRoom(client);
                break;
            case net::PacketType::Ready:
                if (auto request = net::decodeReady(data))
                    _lobby.setReady(client, request->ready);
                break;
            default:
                break;
            }
        }

        void onConnect(GameServer::Endpoint const &sender)
        {
            auto client = _server.findClient(sender);
            if (!client)
                client = _server.addClient(sender);
            if (!client) {
                _server.sendTo(sender, net::encode(net::PacketType::ServerFull));
                return;
            }
            client->get().lastSeen = GameServer::Clock::now();
            _server.sendTo(sender, net::encode(net::WelcomePacket{client->get().id}));
        }

        void onInput(rengine::Engine &e, GameServer::Endpoint const &sender,
                     std::span<const std::uint8_t> data)
        {
            auto found = _server.findClient(sender);
            auto input = net::decodeInput(data);
            if (!found || !input)
                return;
            GameServer::Client &client = found->get();
            if (client.lastSequence &&
                static_cast<std::int32_t>(input->sequence - *client.lastSequence) <= 0)
                return;
            client.lastSequence = input->sequence;
            client.lastSeen = GameServer::Clock::now();
            if (!client.ship)
                return;
            auto &inputs = e.getRegistry().getComponents<PlayerInput>();
            if (*client.ship >= inputs.size() || !inputs[*client.ship])
                return;
            auto &state = *inputs[*client.ship];
            state.queue.emplace_back(input->sequence, input->keys);
            while (state.queue.size() > PlayerInput::MAX_QUEUED)
                state.queue.pop_front();
        }
    };
}

#endif /* !NETWORKRECEIVESYSTEM_HPP_ */
