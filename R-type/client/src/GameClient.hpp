/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient.hpp
*/

#ifndef GAMECLIENT_HPP_
#define GAMECLIENT_HPP_

#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Vector2.hpp>
#include "Animation.hpp"
#include "Engine.hpp"
#include "Protocol.hpp"

namespace rtype
{
    // Client side of the game: sends the local inputs to the server and
    // mirrors the world described by its snapshots. It never runs the game
    // rules itself: entities are drawn a little in the past, interpolated
    // between two snapshots, so they never get ahead of the server.
    class GameClient
    {
    public:
        explicit GameClient(rengine::Engine &engine);

        bool connect(std::string const &host, std::string const &port);
        void update();
        void disconnect();

    private:
        static constexpr std::size_t SHIP_COLORS = 5;

        struct Sample {
            std::uint32_t time;     // server time, ms
            sf::Vector2f position;
            float verticalSpeed;
        };

        // An entity the server told us about. It only gets a local entity once
        // the render time reaches its first sample, and loses it at removeAt.
        struct Remote {
            protocol::EntityKind kind;
            std::uint8_t owner;
            std::deque<Sample> samples;
            std::optional<std::size_t> entity;
            std::optional<std::uint32_t> removeAt;
        };

        rengine::Engine &_engine;
        std::optional<std::uint8_t> _playerId;
        std::uint32_t _inputSeq = 0;
        std::uint8_t _shots = 0;
        sf::Clock _helloClock;
        sf::Clock _lastPacket;

        // Local time minus server time, in ms (network delay included).
        sf::Clock _clock;
        std::optional<double> _clockOffset;

        // Server netId -> entity.
        std::unordered_map<std::uint32_t, Remote> _entities;
        // Parts of the snapshot being received, and the netIds they contained.
        std::uint32_t _snapshotTick = 0;
        std::vector<bool> _partsReceived;
        std::unordered_set<std::uint32_t> _seen;

        std::array<std::shared_ptr<const rengine::AnimationSet>, SHIP_COLORS> _shipAnimations;
        std::shared_ptr<const rengine::AnimationSet> _enemyAnimations;

        void receive();
        void sendInput();
        void onWelcome(protocol::WelcomeMsg const &msg);
        void onReject(protocol::RejectMsg const &msg);
        void onSnapshot(protocol::SnapshotMsg const &msg);

        double now() const;
        void syncClock(std::uint32_t serverTime);
        void applyState(protocol::EntityState const &state, std::uint32_t time);
        void markUnseen(std::uint32_t time);
        void interpolate();
        std::size_t spawn(Remote const &remote, sf::Vector2f position);
        void addAnimatedSprite(rengine::entity_t entity, sf::Texture const &texture,
            std::shared_ptr<const rengine::AnimationSet> const &set, std::string const &clip);
    };
}

#endif /* !GAMECLIENT_HPP_ */
