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
#include <utility>
#include <vector>
#include <random>
#include <asio.hpp>
#include "Engine.hpp"
#include "Protocol.hpp"

namespace rtype {
    class GameServer
    {
    public:
        using Endpoint = asio::ip::udp::endpoint;
        using Clock = std::chrono::steady_clock;
        static constexpr auto CLIENT_TIMEOUT = std::chrono::seconds(5);
        static constexpr std::size_t PLAYER_TEAM = 1;
        static constexpr std::size_t ENEMY_TEAM = 2;

        struct Client
        {
            Endpoint endpoint;
            std::uint32_t id;
            bool inGame = false;
            std::uint32_t shipNetId = 0;
            std::optional<std::size_t> ship;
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

        bool isPlaying() const { return _playing; }
        void startPlaying(Client &client, std::size_t slot);
        void stopPlaying();
        bool isWorldHidden() const { return _worldHidden; }
        void setWorldHidden(bool hidden) { _worldHidden = hidden; }

        std::optional<std::size_t> spawnShip(std::size_t slot);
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
        std::uint32_t allocateNetId() { return _nextNetId++; }

        rengine::Engine const &getEngine() const { return _engine; };
        rengine::Engine &getEngine() { return _engine; };

    private:
        struct ScheduledExplosion
        {
            rengine::Vector2f center;
            bool big;
            int delay;
        };

        rengine::Engine &_engine;
        std::vector<ScheduledExplosion> _explosions;
        std::vector<rengine::Vector2f> _enemyKillSites;
        std::mt19937 _rng{std::random_device{}()};
        std::vector<Client> _clients;
        std::uint32_t _nextNetId = 1;
        std::uint32_t _nextClientId = 1;
        bool _playing = false;
        bool _worldHidden = false;

        rengine::entity_t spawnReplicated(std::uint8_t type);
        void spawnExplosion(rengine::Vector2f center, bool big);
        void onDeath(std::size_t entity);
        void explodeBoss(std::size_t entity);
        void explodeGunship(std::size_t entity);
    };
}

#endif /* !GAMESERVER_HPP_ */
