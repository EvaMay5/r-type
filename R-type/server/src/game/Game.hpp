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
#include <set>
#include <vector>
#include "Engine.hpp"
#include "Messages.hpp"
#include "Protocol.hpp"
#include "FireRequest.hpp"

namespace rtype
{
    // Authoritative simulation of one game (section 7.3). It owns the game
    // entities of the engine's registry: ships, shots and enemies.
    //
    // Lifecycle: prepare() (GAME_START, players loading) -> begin() (all
    // loaded) -> update() every tick -> takeResult() -> stop(). Inputs, waves
    // and snapshots are run by PlayerControlSystem, EnemySpawnSystem and
    // SnapshotSystem.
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

        struct Player {
            std::uint8_t slot = 0;
            bool left = false;
            rtnp::PlayerState state = rtnp::PlayerState::Alive;
            std::uint8_t lives = START_LIVES;
            std::uint32_t score = 0;
            std::optional<std::size_t> ship;
            std::uint64_t respawnTick = 0;
            std::uint64_t invulnerableUntil = 0;
            std::uint32_t lastAppliedInput = 0; // while the player has no ship
        };

        explicit Game(rengine::Engine &engine);

        void setSender(SendToSlot send) { _send = std::move(send); }

        // Spawns one ship per slot and returns them for GAME_START.
        std::vector<rtnp::GameStartSlot> prepare(std::vector<std::uint8_t> const &slots);
        void begin();
        void stop();
        bool isActive() const { return _phase != Phase::Idle; }
        bool isRunning() const { return _phase == Phase::Running; }
        std::uint64_t tick() const { return _tick; }
        std::array<std::optional<Player>, rtnp::MAX_ROOM_PLAYERS> const &players() const { return _players; }
        // Last input applied for this player: what WORLD_SNAPSHOT acks.
        std::uint32_t lastInputSeq(Player const &player) const;
        void sendTo(std::uint8_t slot, rtnp::Message const &message) { if (_send) _send(slot, message); }

        bool waveDue() const;
        // Next wave: WAVE_START is broadcast, returns its number.
        std::uint32_t startWave();
        void spawnFlyer(float x, float y, float speed);

        // Buffers inputs (newest first on the wire). Returns false if the
        // message is malformed: an input_seq more than 120 ahead.
        bool pushInput(std::uint8_t slot, rtnp::PlayerInput const &input);
        // A player left mid-game: its ship is destroyed, the game goes on.
        void removePlayer(std::uint8_t slot);

        // Once per tick, before the systems run.
        void update();
        std::optional<rtnp::GameOver> takeResult();

    private:
        enum class Phase { Idle, Loading, Running, Over };

        rengine::Engine &_engine;
        SendToSlot _send;
        Phase _phase = Phase::Idle;
        std::array<std::optional<Player>, rtnp::MAX_ROOM_PLAYERS> _players;
        std::uint32_t _nextNetId = 1;
        std::uint64_t _tick = 0;
        std::uint32_t _wave = 0;
        std::uint64_t _nextWaveTick = 0;
        std::set<std::size_t> _dying;
        std::optional<rtnp::GameOver> _result;

        void broadcast(rtnp::Message const &message);
        void sendStatus(Player const &player);

        void processDeaths();
        void onShipDestroyed(Player &player);
        void updatePlayers();
        void checkEnd();

        rengine::entity_t spawnReplicated(rtnp::EntityType type);
        void spawnShip(Player &player, bool invulnerable);
        void spawnShot(FireRequest const &request);
        std::size_t countEnemies();
    };
}

#endif /* !GAME_HPP_ */
