/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.cpp
*/

#include "Engine.hpp"
#include <chrono>
#include "components/Controllable.hpp"
#include "components/Drawable.hpp"
#include "components/Position.hpp"
#include "components/Sprite.hpp"
#include "components/Velocity.hpp"

rengine::Engine::Engine(EngineConfig config)
    : _config(std::move(config)),
      _resources(*this),
      _graphics(*this),
      _input(*this),
      _sound(*this),
      _network(*this)
{
    _registry.registerComponent<Position>();
    _registry.registerComponent<Velocity>();
    _registry.registerComponent<Drawable>();
    _registry.registerComponent<Sprite>();
    _registry.registerComponent<Controllable>();
}

rengine::Engine::~Engine()
{
    shutdown();
}

void rengine::Engine::startup()
{
    if (_started) {
        return;
    }
    _resources.startup();
    _graphics.startup();
    _input.startup();
    _sound.startup();
    _network.startup();
    _started = true;
}

void rengine::Engine::shutdown()
{
    if (!_started) {
        return;
    }
    _network.shutdown();
    _sound.shutdown();
    _input.shutdown();
    _graphics.shutdown();
    _resources.shutdown();
    _started = false;
}

void rengine::Engine::run(UpdateCallback const &update)
{
    using clock = std::chrono::steady_clock;
    auto const tick = std::chrono::duration_cast<clock::duration>(
        std::chrono::duration<double>(1.0 / _config.tickRate));
    auto const maxLag = tick * 5;

    startup();
    _running = true;
    auto previous = clock::now();
    clock::duration lag{0};

    while (_running) {
        auto const now = clock::now();
        lag = std::min(lag + (now - previous), maxLag);
        previous = now;

        while (lag >= tick && _running) {
            _input.update();
            _network.update();
            for (auto &system : _systems) {
                system(*this);
            }
            if (update) {
                update(*this);
            }
            _sound.update();
            lag -= tick;
        }
        if (_running) {
            _graphics.draw();
        }
    }
}

void rengine::Engine::quit()
{
    _running = false;
}

void rengine::Engine::addSystem(System system)
{
    _systems.push_back(std::move(system));
}
