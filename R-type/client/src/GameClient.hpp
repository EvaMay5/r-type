/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#ifndef GAMECLIENT_HPP_
#define GAMECLIENT_HPP_

#include <chrono>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <unordered_map>
#include <utility>
#include "Engine.hpp"
#include "Animation.hpp"
#include "Protocol.hpp"

namespace rtype
{
    class GameClient
    {
    public:
        using Clock = std::chrono::steady_clock;
        static constexpr auto CONNECT_RETRY = std::chrono::milliseconds(500);
        static constexpr auto SERVER_TIMEOUT = std::chrono::seconds(5);
        // Remote entities are drawn this far in the past, between two received snapshots
        static constexpr double INTERPOLATION_DELAY = 0.1;
        // Further than this from the server clock, the render clock jumps instead of drifting
        static constexpr double RENDER_RESYNC = 0.25;

        explicit GameClient(rengine::Engine &engine);

        bool isConnected() const { return _localNetId.has_value(); }
        std::optional<std::uint32_t> localNetId() const { return _localNetId; }
        void onWelcome(std::uint32_t shipNetId);
        void resetConnection();

        bool shouldSendConnect();
        std::uint32_t nextInputSequence() { return ++_inputSequence; }
        void touch() { _lastPacket = Clock::now(); }
        bool hasTimedOut() const { return isConnected() && Clock::now() - _lastPacket > SERVER_TIMEOUT; }

        void applySnapshot(net::SnapshotPacket const &snapshot);
        // Moves the local ship right away; the server confirms it later
        void predict(std::uint32_t sequence, std::uint8_t keys);
        // Advances the render clock and places remote entities on it
        void updateRemotes(float dt);

    private:
        struct Sample {
            double time; // server time, in seconds
            sf::Vector2f position;
        };

        struct Remote {
            net::EntityType type;
            std::deque<Sample> samples;
            std::optional<std::size_t> entity; // spawned once the render clock reaches it
            std::optional<double> despawnAt;
        };

        rengine::Engine &_engine;
        std::optional<std::uint32_t> _localNetId;
        std::optional<std::uint32_t> _lastSnapshotTick;
        std::uint32_t _inputSequence = 0;
        Clock::time_point _lastConnectAttempt{};
        Clock::time_point _lastPacket{};

        std::optional<std::size_t> _localShip;
        sf::Vector2f _predicted;
        std::deque<std::pair<std::uint32_t, std::uint8_t>> _pendingInputs; // sent, not acknowledged yet

        std::unordered_map<std::uint32_t, Remote> _remotes;
        std::optional<double> _renderTime;
        double _latestServerTime = 0;

        sf::Texture const &_playerTexture;
        sf::Texture const &_enemyTexture;
        sf::Texture const &_missileTexture;
        sf::SoundBuffer const &_shootSound;
        std::shared_ptr<const rengine::AnimationSet> _shipAnimations;
        std::shared_ptr<const rengine::AnimationSet> _enemyAnimations;

        sf::Vector2f area() const;
        void reconcile(sf::Vector2f server, std::uint32_t ackInput);
        void moveEntity(std::size_t entity, sf::Vector2f position);
        void killEntity(std::size_t entity);
        std::size_t spawn(std::uint32_t netId, net::EntityType type, sf::Vector2f position);
    };
}

#endif /* !GAMECLIENT_HPP_ */
