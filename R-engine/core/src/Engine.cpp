/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.cpp
*/

#include <algorithm>
#include <chrono>
#include <thread>
#include "Engine.hpp"
#include "EngineStopping.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Heal.hpp"
#include "HitBox.hpp"
#include "KeepInWindow.hpp"
#include "Team.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Invinsible.hpp"
#include "NetworkIdentity.hpp"
#include "PositionSystem.hpp"
#include "CollisionSystem.hpp"
#include "LifeSystem.hpp"

rengine::Engine::Engine(EngineConfig config) :
    _config(std::move(config)),
    _registry(*this, _eventBus)
{
    registerDefaultComponents();
    registerDefaultSystems();
}

rengine::Engine::~Engine()
{
    // Reverse order of addition: a module may use the ones added before it.
    while (!_modules.empty())
        _modules.pop_back();
}

void rengine::Engine::run(UpdateCallback const &update)
{
    using clock = std::chrono::steady_clock;
    const auto tickDuration = std::chrono::duration_cast<clock::duration>(
        std::chrono::duration<double>(1.0 / std::max(1u, _config.tickRate)));
    const auto maxLag = tickDuration * 5;

    for (auto &module : _modules)
        module->startup();
    _running = true;
    auto previous = clock::now();
    clock::duration lag{0};

    while (_running) {
        auto const now = clock::now();
        lag = std::min(lag + (now - previous), maxLag);
        previous = now;

        for (auto &module : _modules)
            module->beginFrame();
        while (lag >= tickDuration && _running) {
            tick(update);
            lag -= tickDuration;
        }
        if (_running) {
            for (auto &system : _systems[static_cast<std::size_t>(SystemStage::Render)])
                system->operator()(*this);
            for (auto &module : _modules)
                module->endFrame();
        }
        // Sleep until the next tick is due instead of spinning.
        if (_running && lag < tickDuration)
            std::this_thread::sleep_for(tickDuration - lag);
    }
    _eventBus.publish(EngineStopping{});
    for (auto it = _modules.rbegin(); it != _modules.rend(); ++it)
        (*it)->shutdown();
}

void rengine::Engine::tick(UpdateCallback const &update)
{
    for (auto &module : _modules)
        module->preTick();
    if (update) {
        update(*this);
    }
    for (auto stage : {SystemStage::PreUpdate, SystemStage::Update, SystemStage::PostUpdate}) {
        for (auto &system : _systems[static_cast<std::size_t>(stage)])
            system->operator()(*this);
    }
    ++_tick;
}

void rengine::Engine::quit()
{
    _running = false;
}

void rengine::Engine::registerSystem(std::unique_ptr<ISystem> system, SystemStage stage)
{
    _systems[static_cast<std::size_t>(stage)].push_back(std::move(system));
}

void rengine::Engine::registerDefaultComponents()
{
    _registry.registerComponent<Transform>();
    _registry.registerComponent<Velocity>();
    _registry.registerComponent<Damages>();
    _registry.registerComponent<HitBox>();
    _registry.registerComponent<Heal>();
    _registry.registerComponent<Life>();
    _registry.registerComponent<KeepInWindow>();
    _registry.registerComponent<Team>();
    _registry.registerComponent<Invinsible>();
    _registry.registerComponent<KillWhenOutOfWindow>();
    _registry.registerComponent<NetworkIdentity>();
}

void rengine::Engine::registerDefaultSystems()
{
    registerSystem(std::make_unique<PositionSystem>());
    registerSystem(std::make_unique<CollisionSystem>());
    registerSystem(std::make_unique<LifeSystem>(*this));
}
