/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** WorldMirror
*/

#ifndef WORLDMIRROR_HPP_
#define WORLDMIRROR_HPP_

#include <cstdint>
#include <deque>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include "Engine.hpp"
#include "Messages.hpp"
#include "Vector2.hpp"
#include "EntityFactory.hpp"
#include "ShipPrediction.hpp"

namespace rtype
{
    // Mirrors the server's entities. The local ship is predicted
    // (ShipPrediction); the others are drawn INTERPOLATION_DELAY in the past,
    // between the two snapshots around that time.
    class WorldMirror
    {
    public:
        static constexpr std::size_t MAX_ENTITIES = rtnp::SNAPSHOT_MAX_ENTITIES * 2;
        static constexpr std::size_t MAX_REMEMBERED_DESTROYS = 65536;
        static constexpr double INTERPOLATION_DELAY = 0.1;
        static constexpr double RENDER_RESYNC = 0.25;
        static constexpr double RENDER_DRIFT_CORRECTION = 0.02;
        static constexpr double MAX_EXTRAPOLATION = 0.25; // section 7.3

        explicit WorldMirror(rengine::Engine &engine) : _engine(engine), _factory(engine), _prediction(engine) {}

        void setLocalSlot(std::uint8_t slot) { _localSlot = slot; }

        void apply(rtnp::WorldSnapshot const &snapshot);
        void destroy(rtnp::EntityDestroy const &message);
        // Run by RemoteInterpolationSystem.
        void updateRemotes(float dt);
        void clear();

        EntityFactory &factory() { return _factory; }
        ShipPrediction &prediction() { return _prediction; }

    private:
        struct Sample {
            double time;
            rengine::Vector2f position;
            rengine::Vector2f velocity;
        };

        struct Remote {
            rtnp::EntityState state;
            std::deque<Sample> samples;
            std::optional<std::size_t> entity;
            std::optional<double> despawnAt;
        };

        struct Local {
            std::uint32_t netId;
            std::size_t entity;
        };

        rengine::Engine &_engine;
        EntityFactory _factory;
        ShipPrediction _prediction;
        std::optional<std::uint8_t> _localSlot;
        std::optional<Local> _local;
        std::unordered_map<std::uint32_t, Remote> _remotes;
        std::unordered_set<std::uint32_t> _destroyed;
        std::optional<std::uint32_t> _newestTick;
        std::optional<double> _renderTime;
        double _latestServerTime = 0;

        void applyLocal(rtnp::EntityState const &state, std::uint32_t lastInputSeq);
        void setFlags(std::size_t entity, std::uint8_t flags);
        void moveEntity(std::size_t entity, rengine::Vector2f position);
        void killEntity(std::size_t entity);
    };
}

#endif /* !WORLDMIRROR_HPP_ */
