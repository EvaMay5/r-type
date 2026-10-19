/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.cpp
*/

#include <chrono>
#include <thread>
#include "Engine.hpp"
#include "Controllable.hpp"
#include "Transform.hpp"
#include "Sprite.hpp"
#include "Animation.hpp"
#include "Velocity.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Heal.hpp"
#include "HitBox.hpp"
#include "KeepInWindow.hpp"
#include "Team.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "ScrollingBackground.hpp"
#include "Invinsible.hpp"
#include "NetworkIdentity.hpp"
#include "Interpolation.hpp"
#include "ControlSystem.hpp"
#include "DrawSystem.hpp"
#include "PositionSystem.hpp"
#include "BackgroundScrollSystem.hpp"
#include "AnimationSystem.hpp"
#include "CollisionSystem.hpp"
#include "LifeSystem.hpp"
#include "InterpolationSystem.hpp"

rengine::Engine::Engine(EngineConfig config) :
    _config(std::move(config)),
    _resourcesManager(*this),
    _graphicsManager(*this),
    _inputManager(*this),
    _networkManager(*this),
    _soundManager(*this)
{
    registerDefaultComponents();
    registerDefaultSystems();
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
    _resourcesManager.startup();
    _graphicsManager.startup();
    _inputManager.startup();
    _networkManager.startup();
    _soundManager.startup();
    _started = true;
}

void rengine::Engine::shutdown()
{
    if (!_started) {
        return;
    }
    _networkManager.shutdown();
    _inputManager.shutdown();
    _graphicsManager.shutdown();
    _resourcesManager.shutdown();
    _soundManager.shutdown();
    _started = false;
}

void rengine::Engine::run(UpdateCallback const &update)
{
    using clock = std::chrono::steady_clock;
    const auto tick = std::chrono::duration_cast<clock::duration>(
        std::chrono::duration<double>(1.0 / _config.tickRate));

    startup();
    _running = true;
    auto nextTick = clock::now();

    while (_running) {
        _inputManager.update();
        _networkManager.update();
        _soundManager.update();
        _graphicsManager.clear();
        for (auto &stage : _systems) {
            for (auto &system : stage) {
                system->operator()(*this);
            }
        }
        if (update) {
            update(*this);
        }
        _graphicsManager.display();

        // With a window, vsync / the frame limit paces the loop; headless we sleep.
        if (_config.headless) {
            nextTick += tick;
            auto const now = clock::now();
            if (now - nextTick > tick * 5)
                nextTick = now; // too far behind: drop the backlog instead of spinning
            std::this_thread::sleep_until(nextTick);
        }
    }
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
    _registry.registerComponent<Sprite>();
    _registry.registerComponent<Controllable>();
    _registry.registerComponent<Animation>();
    _registry.registerComponent<Damages>();
    _registry.registerComponent<HitBox>();
    _registry.registerComponent<Heal>();
    _registry.registerComponent<Life>();
    _registry.registerComponent<KeepInWindow>();
    _registry.registerComponent<Team>();
    _registry.registerComponent<ScrollingBackground>();
    _registry.registerComponent<Invinsible>();
    _registry.registerComponent<KillWhenOutOfWindow>();
    _registry.registerComponent<NetworkIdentity>();
    _registry.registerComponent<Interpolation>();
}

void rengine::Engine::registerDefaultSystems()
{
    registerSystem(std::make_unique<ControlSystem>());
    registerSystem(std::make_unique<BackgroundScrollSystem>());
    registerSystem(std::make_unique<PositionSystem>());
    registerSystem(std::make_unique<InterpolationSystem>());
    registerSystem(std::make_unique<AnimationSystem>());
    registerSystem(std::make_unique<CollisionSystem>());
    registerSystem(std::make_unique<LifeSystem>(*this));
    registerSystem(std::make_unique<DrawSystem>(), SystemStage::Render);
}
