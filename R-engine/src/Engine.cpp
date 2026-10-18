/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.cpp
*/

#include <thread>
#include "Engine.hpp"
#include "ActionState.hpp"
#include "Controllable.hpp"
#include "DestroyOnCollision.hpp"
#include "LocalPlayer.hpp"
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
#include "Invincible.hpp"
#include "NetComponents.hpp"
#include "EntityDestroyed.hpp"
#include "LocalInputSystem.hpp"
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
    _soundManager(*this),
    _netServer(*this),
    _netClient(*this)
{
    registerDefaultComponents();
    registerDefaultSystems();
    if (!_config.headless)
        _netClient.setInputSource([this] { return _inputManager.getActions(); });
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
    if (!_config.headless) {
        _graphicsManager.startup();
        _inputManager.startup();
        _soundManager.startup();
    }
    _started = true;
}

void rengine::Engine::shutdown()
{
    if (!_started) {
        return;
    }
    _netClient.disconnect();
    _netServer.stop();
    if (!_config.headless) {
        _soundManager.shutdown();
        _inputManager.shutdown();
        _graphicsManager.shutdown();
    }
    _resourcesManager.shutdown();
    _started = false;
}

void rengine::Engine::run(UpdateCallback const &update)
{
    using clock = std::chrono::steady_clock;
    auto const tickDuration = std::chrono::duration_cast<clock::duration>(
        std::chrono::duration<double>(1.0 / std::max(1u, _config.tickRate)));
    // After a freeze, the game slows down instead of running hundreds of ticks at once.
    auto const maxLag = tickDuration * 5;

    startup();
    _running = true;
    auto previous = clock::now();
    clock::duration lag{0};

    while (_running) {
        auto const now = clock::now();
        lag = std::min(lag + (now - previous), maxLag);
        previous = now;

        if (!_config.headless)
            _inputManager.update();
        while (lag >= tickDuration && _running) {
            tick(update);
            lag -= tickDuration;
        }
        if (_config.headless) {
            std::this_thread::sleep_until(now + (tickDuration - lag));
            continue;
        }
        _soundManager.update();
        _graphicsManager.clear();
        for (auto &system : _frameSystems)
            (*system)(*this);
        _graphicsManager.display();
    }
    shutdown();
}

void rengine::Engine::tick(UpdateCallback const &update)
{
    _netServer.beginTick();
    _netClient.beginTick();
    if (update)
        update(*this);
    for (auto &system : _tickSystems)
        (*system)(*this);
    flushDestroyed();
    _netServer.endTick();
    _netClient.endTick();
    ++_tick;
}

void rengine::Engine::flushDestroyed()
{
    // Handlers may destroy more entities (e.g. children): a few passes at most.
    for (int pass = 0; pass < 8; ++pass) {
        auto dead = _registry.takePendingDestroy();
        if (dead.empty())
            return;
        for (auto const &entity : dead)
            _eventBus.publish(EntityDestroyed{entity});
        for (auto const &entity : dead)
            _registry.killEntity(entity);
    }
}

void rengine::Engine::quit()
{
    _running = false;
}

void rengine::Engine::registerSystem(std::unique_ptr<ISystem> system, SystemStage stage)
{
    if (stage == SystemStage::Frame) {
        // Nothing is drawn on a headless engine.
        if (!_config.headless)
            _frameSystems.push_back(std::move(system));
        return;
    }
    _tickSystems.push_back(std::move(system));
}

void rengine::Engine::registerDefaultComponents()
{
    _registry.registerComponent<Transform>();
    _registry.registerComponent<Velocity>();
    _registry.registerComponent<Sprite>();
    _registry.registerComponent<Controllable>();
    _registry.registerComponent<ActionState>();
    _registry.registerComponent<LocalPlayer>();
    _registry.registerComponent<Animation>();
    _registry.registerComponent<Damages>();
    _registry.registerComponent<HitBox>();
    _registry.registerComponent<Heal>();
    _registry.registerComponent<Life>();
    _registry.registerComponent<KeepInWindow>();
    _registry.registerComponent<Team>();
    _registry.registerComponent<ScrollingBackground>();
    _registry.registerComponent<Invincible>();
    _registry.registerComponent<KillWhenOutOfWindow>();
    _registry.registerComponent<DestroyOnCollision>();
    _registry.registerComponent<Replicated>();
    _registry.registerComponent<NetworkId>();
    _registry.registerComponent<NetOwner>();
    _registry.registerComponent<Interpolation>();
}

void rengine::Engine::registerDefaultSystems()
{
    if (!_config.headless)
        registerSystem(std::make_unique<LocalInputSystem>());
    registerSystem(std::make_unique<ControlSystem>());
    registerSystem(std::make_unique<PositionSystem>());
    registerSystem(std::make_unique<CollisionSystem>());
    registerSystem(std::make_unique<LifeSystem>(*this));
    registerSystem(std::make_unique<BackgroundScrollSystem>(), SystemStage::Frame);
    registerSystem(std::make_unique<InterpolationSystem>(), SystemStage::Frame);
    registerSystem(std::make_unique<AnimationSystem>(), SystemStage::Frame);
    registerSystem(std::make_unique<DrawSystem>(), SystemStage::Frame);
}
