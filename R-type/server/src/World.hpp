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
#include <random>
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
        static constexpr auto START_OUTCOME_PREFIX = "level";
        static constexpr std::size_t PLAYER_TEAM = 1;
        static constexpr std::size_t ENEMY_TEAM = 2;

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
        void start(std::vector<std::pair<std::uint32_t, std::uint8_t>> const &members,
                   std::uint8_t level);
        void stop();
        void removePlayer(std::uint32_t clientId);
        void pushInput(std::uint32_t clientId, net::InputPacket const &input);

        bool isPlaying() const { return _playing; }
        bool isWorldHidden() const { return _worldHidden; }
        void setWorldHidden(bool hidden) { _worldHidden = hidden; }
        std::uint32_t shipNetId(std::uint32_t clientId) const;
        std::string scene();
        std::vector<Player> const &players() const { return _players; }

        std::uint32_t allocateNetId() { return _nextNetId++; }
        std::size_t spawnMissile(float x, float y, int damage = 1);
        std::size_t spawnChargedMissile(float x, float y, std::uint8_t level, int bonusDamage = 0);
        std::size_t spawnEnemyMissile(float x, float y, float vx, float vy);
        std::optional<std::size_t> spawnProjectile(net::EntityType type, float x, float y, float vx,
                                                   float vy);
        std::size_t spawnPowerUp(net::PowerUpKind kind, rengine::Vector2f center);
        std::vector<rengine::Vector2f> takeEnemyKillSites()
        {
            return std::exchange(_enemyKillSites, {});
        }
        std::vector<rengine::Vector2f> playerPositions();
        std::vector<rengine::Vector2f> playerCenters();
        rengine::Vector2f centerOf(std::size_t entity);
        void destroy(std::size_t entity);

        void scheduleExplosion(rengine::Vector2f center, bool big, int delay = 0);
        void updateScheduledEffects();

        rengine::Engine &engine() { return _engine; }
        rengine::SceneManager &scenes();
        GameServer &server() { return _server; }

    private:
        struct ScheduledExplosion
        {
            rengine::Vector2f center;
            bool big;
            int delay;
        };

        GameServer &_server;
        std::uint16_t _roomId;
        rengine::Engine _engine;
        std::vector<Player> _players;
        std::vector<ScheduledExplosion> _explosions;
        std::vector<rengine::Vector2f> _enemyKillSites;
        std::mt19937 _rng{std::random_device{}()};
        std::uint32_t _nextNetId = 1;
        bool _playing = false;
        bool _worldHidden = false;

        std::optional<std::reference_wrapper<Player>> findPlayer(std::uint32_t clientId);
        rengine::entity_t spawnReplicated(net::EntityType type);
        std::optional<std::size_t> spawnShip(std::size_t slot);
        void spawnExplosion(rengine::Vector2f center, bool big);
        void onDeath(std::size_t entity);
        void explodeBoss(std::size_t entity);
        void explodeGunship(std::size_t entity);
    };
}

#endif /* !WORLD_HPP_ */
