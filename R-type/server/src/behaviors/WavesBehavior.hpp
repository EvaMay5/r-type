/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** WavesBehavior
*/

#ifndef WAVESBEHAVIOR_HPP_
#define WAVESBEHAVIOR_HPP_

#include <algorithm>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Engine.hpp"
#include "HitBox.hpp"
#include "ISceneBehavior.hpp"
#include "NetworkIdentity.hpp"
#include "SceneManager.hpp"
#include "Transform.hpp"

namespace rtype {
    // {
    //   "type": "waves",
    //   "emit": "won",            outcome once every wave spawned and all its entities died
    //   "wrap": true,             entities leaving on the left come back on the right
    //   "waves": [
    //     { "at": 0, "prefab": "enemy", "count": 3, "interval": 90, "x": 800, "y": 100 }
    //   ]                         at/interval in ticks; x defaults to the world's right edge,
    // }                           y to a random height
    class WavesBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit WavesBehavior(nlohmann::json const &params) :
            _outcome(params.value("emit", "won")),
            _wrap(params.value("wrap", true))
        {
            for (auto const &w : params.at("waves")) {
                Wave wave{
                    .at = w.value("at", std::uint64_t{0}),
                    .prefab = w.at("prefab").get<std::string>(),
                    .left = w.value("count", 1u),
                    .interval = std::max(1u, w.value("interval", 60u)),
                };
                if (w.contains("x"))
                    wave.x = w.at("x").get<float>();
                if (w.contains("y"))
                    wave.y = w.at("y").get<float>();
                _waves.push_back(std::move(wave));
            }
        }

        void onUpdate(rengine::SceneManager &scenes, rengine::Engine &engine) override
        {
            std::uint64_t const tick = scenes.ticksInScene();

            for (auto &wave : _waves)
                if (wave.left > 0 && tick >= wave.at && (tick - wave.at) % wave.interval == 0)
                    spawn(scenes, engine, wave);
            forgetDead(engine);
            if (_wrap)
                wrapAround(engine);
            if (!_done && allSpawned() && _alive.empty()) {
                _done = true;
                scenes.emit(_outcome);
            }
        }

    private:
        struct Wave
        {
            std::uint64_t at;
            std::string prefab;
            unsigned int left;
            unsigned int interval;
            std::optional<float> x;
            std::optional<float> y;
        };

        // The entity index plus its netId: an index can be reused once its entity died.
        struct Spawned
        {
            std::size_t entity;
            std::uint32_t netId;
        };

        std::string _outcome;
        bool _wrap;
        std::vector<Wave> _waves;
        std::vector<Spawned> _alive;
        bool _done = false;
        std::mt19937 _rng{std::random_device{}()};

        void spawn(rengine::SceneManager &scenes, rengine::Engine &engine, Wave &wave)
        {
            --wave.left;
            auto const entity = scenes.instantiate(wave.prefab);
            if (!entity)
                return;
            auto &r = engine.getRegistry();
            auto &transforms = r.getComponents<rengine::Transform>();
            auto const &hitboxes = r.getComponents<rengine::HitBox>();
            auto const &ids = r.getComponents<rengine::NetworkIdentity>();
            rengine::Vector2f const world = engine.getConfig().worldSize;
            float const height = *entity < hitboxes.size() && hitboxes[*entity]
                                     ? hitboxes[*entity]->size.y
                                     : 0.f;

            if (*entity >= transforms.size() || !transforms[*entity])
                r.addComponent(*entity, rengine::Transform());
            std::uniform_real_distribution<float> randomY(0.f, std::max(0.f, world.y - height));
            transforms[*entity]->position = {wave.x.value_or(world.x),
                                             wave.y.value_or(randomY(_rng))};
            if (*entity < ids.size() && ids[*entity])
                _alive.push_back({*entity, ids[*entity]->netId});
        }

        void forgetDead(rengine::Engine &engine)
        {
            auto const &ids = engine.getRegistry().getComponents<rengine::NetworkIdentity>();

            std::erase_if(_alive, [&ids](Spawned const &s) {
                return s.entity >= ids.size() || !ids[s.entity] || ids[s.entity]->netId != s.netId;
            });
        }

        void wrapAround(rengine::Engine &engine)
        {
            auto &r = engine.getRegistry();
            auto &transforms = r.getComponents<rengine::Transform>();
            auto const &hitboxes = r.getComponents<rengine::HitBox>();
            float const worldWidth = engine.getConfig().worldSize.x;

            for (auto const &s : _alive) {
                if (s.entity >= transforms.size() || !transforms[s.entity])
                    continue;
                float const width = s.entity < hitboxes.size() && hitboxes[s.entity]
                                        ? hitboxes[s.entity]->size.x
                                        : 0.f;
                auto &position = transforms[s.entity]->position;
                if (position.x < -width)
                    position.x += worldWidth + width;
            }
        }

        bool allSpawned() const
        {
            return std::all_of(_waves.begin(), _waves.end(),
                               [](Wave const &w) { return w.left == 0; });
        }
    };
}

#endif /* !WAVESBEHAVIOR_HPP_ */
