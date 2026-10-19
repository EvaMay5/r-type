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
#include <memory>
#include <optional>
#include <unordered_map>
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

    private:
        rengine::Engine &_engine;
        std::optional<std::uint32_t> _localNetId;
        std::optional<std::uint32_t> _lastSnapshotTick;
        std::uint32_t _inputSequence = 0;
        Clock::time_point _lastConnectAttempt{};
        Clock::time_point _lastPacket{};
        std::unordered_map<std::uint32_t, std::size_t> _entities;

        sf::Texture const &_playerTexture;
        sf::Texture const &_enemyTexture;
        sf::Texture const &_missileTexture;
        sf::SoundBuffer const &_shootSound;
        std::shared_ptr<const rengine::AnimationSet> _shipAnimations;
        std::shared_ptr<const rengine::AnimationSet> _enemyAnimations;

        std::size_t spawn(net::EntityState const &state);
    };
}

#endif /* !GAMECLIENT_HPP_ */
