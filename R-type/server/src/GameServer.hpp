/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameServer.hpp
*/

#ifndef GAMESERVER_HPP_
#define GAMESERVER_HPP_

#include <cstdint>
#include <map>
#include <optional>
#include <SFML/System/Clock.hpp>
#include "Engine.hpp"
#include "Protocol.hpp"

namespace rtype
{
    // Authoritative side of the game: owns the simulation, applies the inputs
    // received from the clients and sends them the world every tick.
    class GameServer
    {
    public:
        explicit GameServer(rengine::Engine &engine);

        bool start(std::uint16_t port);
        void update();

    private:
        struct Client {
            std::uint8_t playerId;
            std::optional<std::size_t> ship;
            std::uint32_t lastSeq = 0;
            std::uint8_t buttons = 0;
            std::uint8_t shots = 0;
            sf::Clock lastSeen;
        };
        using ClientMap = std::map<rengine::udp::endpoint, Client>;

        rengine::Engine &_engine;
        ClientMap _clients;
        std::uint32_t _nextNetId = 1;
        std::uint32_t _tick = 0;
        sf::Clock _clock;
        sf::Clock _waveClock;

        void receive();
        void onHello(rengine::udp::endpoint const &sender, std::uint8_t version);
        void onInput(Client &client, protocol::InputMsg const &input);
        ClientMap::iterator removeClient(ClientMap::iterator it);
        void dropTimedOutClients();

        void applyInputs();
        void spawnWaves();
        void removeOffscreenEnemies();
        void broadcastSnapshot();

        std::optional<std::uint8_t> freePlayerId() const;
        rengine::entity_t spawnReplicated(protocol::EntityKind kind, std::uint8_t owner);
        std::size_t spawnShip(std::uint8_t playerId);
        void spawnMissile(Client const &client);
        void spawnEnemy(float x, float y);
        void destroy(std::size_t entity);
    };
}

#endif /* !GAMESERVER_HPP_ */
