/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameServer
*/

#ifndef GAMESERVER_HPP_
#define GAMESERVER_HPP_

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <vector>
#include <asio.hpp>
#include "Engine.hpp"

namespace rtype {
    class GameServer
    {
    public:
        using Endpoint = asio::ip::udp::endpoint;
        using Clock = std::chrono::steady_clock;
        static constexpr auto CLIENT_TIMEOUT = std::chrono::seconds(5);

        struct Client
        {
            Endpoint endpoint;
            std::uint32_t id;
            std::optional<std::uint32_t> lastSequence;
            Clock::time_point lastSeen;
        };

        using ClientRef = std::optional<std::reference_wrapper<Client>>;

        explicit GameServer(rengine::Engine &engine);

        ClientRef findClient(Endpoint const &endpoint);
        ClientRef findClient(std::uint32_t id);
        ClientRef addClient(Endpoint const &endpoint);
        void removeClient(Endpoint const &endpoint);
        void removeTimedOutClients();
        std::vector<Client> const &clients() const { return _clients; }

        void sendTo(Endpoint const &endpoint, std::span<const std::uint8_t> data);
        void broadcast(std::span<const std::uint8_t> data);

        rengine::Engine const &getEngine() const { return _engine; };
        rengine::Engine &getEngine() { return _engine; };

    private:
        rengine::Engine &_engine;
        std::vector<Client> _clients;
        std::uint32_t _nextClientId = 1;
    };
}

#endif /* !GAMESERVER_HPP_ */
