/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ClientReplication
*/

#ifndef CLIENTREPLICATION_HPP_
#define CLIENTREPLICATION_HPP_

#include <cstdint>
#include <optional>
#include <span>
#include <unordered_map>
#include "Entity.hpp"

namespace rengine
{
    class Engine;

    // Mirrors the server's Replicated entities in the local registry. The
    // client never simulates them: it applies Spawn / Destroy / Snapshot.
    class ClientReplication
    {
    public:
        // Bound against a misbehaving server.
        static constexpr std::size_t MAX_ENTITIES = 8192;

        explicit ClientReplication(Engine &engine) : _engine(engine) {}

        // Each returns false if the payload is malformed.
        bool onSpawn(std::span<const std::uint8_t> payload);
        bool onDestroy(std::span<const std::uint8_t> payload);
        bool onSnapshot(std::span<const std::uint8_t> payload);
        // Destroys every mirrored entity (on disconnection).
        void clear();

        std::optional<entity_t> find(std::uint32_t netId) const;
        std::size_t entityCount() const { return _entities.size(); }
        std::optional<std::uint32_t> newestTick() const { return _hasTick ? std::optional(_newestTick) : std::nullopt; }
        // Last input of ours the server had applied in the newest snapshot.
        std::uint32_t lastProcessedInput() const { return _lastProcessedInput; }

    private:
        Engine &_engine;
        std::unordered_map<std::uint32_t, std::size_t> _entities; // network id -> registry index
        bool _hasTick = false;
        std::uint32_t _newestTick = 0;
        std::uint32_t _lastProcessedInput = 0;
    };
}

#endif /* !CLIENTREPLICATION_HPP_ */
