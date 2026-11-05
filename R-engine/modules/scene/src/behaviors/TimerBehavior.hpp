/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** TimerBehavior
*/

#ifndef TIMERBEHAVIOR_HPP_
#define TIMERBEHAVIOR_HPP_

#include <string>
#include <nlohmann/json.hpp>
#include "ISceneBehavior.hpp"
#include "SceneManager.hpp"

namespace rengine {
    // { "type": "timer", "ticks": 180, "emit": "done" }
    // Emits an outcome once the scene has run for `ticks` ticks.
    class TimerBehavior : public ISceneBehavior
    {
    public:
        explicit TimerBehavior(nlohmann::json const &params) :
            _ticks(params.at("ticks").get<std::uint64_t>()),
            _outcome(params.value("emit", "done"))
        {}

        void onUpdate(SceneManager &scenes, Engine &) override
        {
            if (!_done && scenes.ticksInScene() >= _ticks) {
                _done = true;
                scenes.emit(_outcome);
            }
        }

    private:
        std::uint64_t _ticks;
        std::string _outcome;
        bool _done = false;
    };
}

#endif /* !TIMERBEHAVIOR_HPP_ */
