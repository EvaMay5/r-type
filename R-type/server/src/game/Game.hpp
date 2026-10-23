/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Game
*/

#ifndef GAME_HPP_
#define GAME_HPP_

#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <random>
#include <set>
#include <vector>
#include "Engine.hpp"
#include "Messages.hpp"
#include "Protocol.hpp"
#include "FireRequest.hpp"
#include "ShipControlSystem.hpp"

namespace rtype
{
    // Authoritative simulation of one game (section 7.3). It owns the game
    // entities of the engine's registry: ships, shots and enemies.
    //
    // Lifecycle: prepare() (GAME_START, players loading) -> begin() (all
    // loaded) -> update() every tick -> takeResult() -> stop().
    //
    // There is one registry per engine, so the server runs one Game at a time
    // (see Lobby::MAX_HOSTED_ROOMS).
    class Game
    {
    public:
        using SendToSlot = std::function<void(std::uint8_t slot, rtnp::Message const &)>;

        static constexpr std::uint8_t START_LIVES = 3;
        static constexpr std::uint32_t WAVE_COUNT = 10;
        static constexpr std::uint64_t FIRST_WAVE_DELAY = 2 * rtnp::TICK_RATE;
        static constexpr std::uint64_t WAVE_INTERVAL = 4 * rtnp::TICK_RATE;
        static constexpr std::uint64_t RESPAWN_DELAY = 2 * rtnp::TICK_RATE;
        static constexpr std::uint64_t INVULNERABILITY = 2 * rtnp::TICK_RATE;
        static constexpr std::uint32_t FLYER_POINTS = 100;

        explicit Game(rengine::Engine &engine);

        void setSender(SendToSlot send) { _send = std::move(send); }

        // Spawns one ship per slot and returns them for GAME_START.
        std::vector<rtnp::GameStartSlot> prepare(std::vector<std::uint8_t> const &slots);
        void begin();
        void stop();
        bool isActive() const { return _phase != Phase::Idle; }

        // Buffers inputs (newest first on the wire). Returns false if the
        // message is malformed: an input_seq more than 120 ahead.
        bool pushInput(std::uint8_t slot, rtnp::PlayerInput const &input);
        // A player left mid-game: its ship is destroyed, the game goes on.
        void removePlayer(std::uint8_t slot);

        // Once per tick, before the engine systems run.
        void update();
        std::optional<rtnp::GameOver> takeResult();

    private:
        enum class Phase { Idle, Loading, Running, Over };

        struct Player {
            std::uint8_t slot = 0;
            bool left = false;
            rtnp::PlayerState state = rtnp::PlayerState::Alive;
            std::uint8_t lives = START_LIVES;
            std::uint32_t score = 0;
            std::optional<std::size_t> ship;
            std::uint64_t respawnTick = 0;
            std::uint64_t invulnerableUntil = 0;
            std::uint8_t buttons = 0;
            std::uint32_t lastAppliedInput = 0;
            std::deque<rtnp::InputFrame> inputs;
        };

        rengine::Engine &_engine;
        SendToSlot _send;
        // Run from update() rather than registered: engine tick systems run
        // after PositionSystem, which would move ships one tick late.
        ShipControlSystem _shipControl;
        Phase _phase = Phase::Idle;
        std::array<std::optional<Player>, rtnp::MAX_ROOM_PLAYERS> _players;
        std::uint32_t _nextNetId = 1;
        std::uint64_t _tick = 0;
        std::uint32_t _wave = 0;
        std::uint64_t _nextWaveTick = 0;
        std::set<std::size_t> _dying;
        std::optional<rtnp::GameOver> _result;
        std::mt19937 _rng{std::random_device{}()};

        void broadcast(rtnp::Message const &message);
        void sendStatus(Player const &player);

        void applyInputs();
        void processDeaths();
        void onShipDestroyed(Player &player);
        void updatePlayers();
        void updateWaves();
        void checkEnd();
        void sendSnapshots();

        rengine::entity_t spawnReplicated(rtnp::EntityType type, std::uint8_t variant);
        void spawnShip(Player &player, bool invulnerable);
        void spawnShot(FireRequest const &request);
        void spawnFlyer(float x, float y, float speed);
        std::size_t countEnemies();
    };
}

#endif /* !GAME_HPP_ */
