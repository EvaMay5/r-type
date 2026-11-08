/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** BlockBreakBindings
*/

#include <memory>
#include "BlockBreakBindings.hpp"
#include "Ball.hpp"
#include "Brick.hpp"
#include "BrickGridBehavior.hpp"
#include "Centered.hpp"
#include "Hud.hpp"
#include "LevelBehavior.hpp"
#include "Paddle.hpp"
#include "WaitKeyBehavior.hpp"

using json = nlohmann::json;

namespace {
    class NewGameBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit NewGameBehavior(blockbreak::Session &session) :
            _session(session)
        {}

        void onEnter(rengine::SceneManager &, rengine::Engine &) override { _session.reset(); }

    private:
        blockbreak::Session &_session;
    };
}

void blockbreak::registerBlockBreakBindings(rengine::SceneManager &scenes, Session &session)
{
    scenes.registerComponent<Paddle>("Paddle", [](json const &p) {
        return Paddle{.speed = p.is_object() ? p.value("speed", 12.f) : 12.f};
    });
    scenes.registerComponent<Ball>("Ball", [](json const &p) {
        Ball ball;
        if (p.is_object()) {
            ball.baseSpeed = p.value("speed", ball.baseSpeed);
            ball.speedUp = p.value("speedUp", ball.speedUp);
            ball.maxSpeed = p.value("maxSpeed", ball.maxSpeed);
        }
        ball.speed = ball.baseSpeed;
        return ball;
    });
    scenes.registerComponent<Brick>("Brick", [](json const &p) {
        return Brick{.points = p.is_number() ? p.get<int>() : p.value("points", 10)};
    });
    scenes.registerComponent<Centered>("Centered", [](json const &) { return Centered{}; });
    scenes.registerComponent<Hud>("Hud", [](json const &p) {
        return Hud{.format =
                       p.is_string() ? p.get<std::string>() : p.at("format").get<std::string>()};
    });

    scenes.registerBehavior("brickGrid", [](json const &params) {
        return std::make_unique<BrickGridBehavior>(params);
    });
    scenes.registerBehavior(
        "waitKey", [](json const &params) { return std::make_unique<WaitKeyBehavior>(params); });
    scenes.registerBehavior(
        "level", [&session](json const &) { return std::make_unique<LevelBehavior>(session); });
    scenes.registerBehavior(
        "newGame", [&session](json const &) { return std::make_unique<NewGameBehavior>(session); });
}
