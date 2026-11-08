/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** World
*/

#ifndef WORLD_HPP_
#define WORLD_HPP_

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "Engine.hpp"
#include "Protocol.hpp"
#include "SceneManager.hpp"

namespace rtype {
    class GameServer;
    class Lobby;

    class World
    {
    public:
        static constexpr auto LOBBY_SCENE = "lobby";
        static constexpr auto START_OUTCOME = "start";

        struct Player
        {
            std::uint32_t clientId;
            std::optional<std::size_t> ship;
            std::uint32_t shipNetId = 0;
        };

        World(GameServer &server, Lobby &lobby, std::uint16_t roomId);
        World(World const &) = delete;
        World &operator=(World const &) = delete;

        void step();
        void start(std::vector<std::pair<std::uint32_t, std::uint8_t>> const &members);
        void stop();
        void removePlayer(std::uint32_t clientId);
        void pushInput(std::uint32_t clientId, net::InputPacket const &input);

        bool isPlaying() const { return _playing; }
        std::uint32_t shipNetId(std::uint32_t clientId) const;
        std::string scene();
        std::vector<Player> const &players() const { return _players; }

        std::uint32_t allocateNetId() { return _nextNetId++; }
        std::size_t spawnMissile(float x, float y);
        std::size_t spawnEnemyMissile(float x, float y, float vx, float vy);
        std::vector<rengine::Vector2f> playerPositions();

        rengine::Engine &engine() { return _engine; }
        rengine::SceneManager &scenes();
        GameServer &server() { return _server; }

    private:
        GameServer &_server;
        std::uint16_t _roomId;
        rengine::Engine _engine;
        std::vector<Player> _players;
        std::uint32_t _nextNetId = 1;
        bool _playing = false;

        Player *findPlayer(std::uint32_t clientId);
        rengine::entity_t spawnReplicated(net::EntityType type);
        std::optional<std::size_t> spawnShip(std::size_t slot);
        void destroy(std::size_t entity);
    };
}

#endif /* !WORLD_HPP_ */
