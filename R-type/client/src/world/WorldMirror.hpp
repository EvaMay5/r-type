/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** WorldMirror
*/

#ifndef WORLDMIRROR_HPP_
#define WORLDMIRROR_HPP_

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include "Engine.hpp"
#include "Messages.hpp"
#include "EntityFactory.hpp"

namespace rtype
{
    // Applies WORLD_SNAPSHOT and ENTITY_DESTROY to the local registry
    // (snapshot rules of section 7.3). The client never simulates gameplay.
    class WorldMirror
    {
    public:
        // Robustness bounds against a misbehaving server.
        static constexpr std::size_t MAX_ENTITIES = rtnp::SNAPSHOT_MAX_ENTITIES * 2;
        static constexpr std::size_t MAX_REMEMBERED_DESTROYS = 65536;

        explicit WorldMirror(rengine::Engine &engine) : _engine(engine), _factory(engine) {}

        void apply(rtnp::WorldSnapshot const &snapshot);
        void destroy(rtnp::EntityDestroy const &message);
        // GAME_OVER / new game: removes every mirrored entity.
        void clear();

        EntityFactory &factory() { return _factory; }

    private:
        rengine::Engine &_engine;
        EntityFactory _factory;
        std::unordered_map<std::uint32_t, std::size_t> _entities; // netId -> registry index
        std::unordered_set<std::uint32_t> _destroyed;
        std::optional<std::uint32_t> _newestTick;
    };
}

#endif /* !WORLDMIRROR_HPP_ */
