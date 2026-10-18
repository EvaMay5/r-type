/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.hpp
*/

#ifndef ENGINE_HPP_
    #define ENGINE_HPP_

#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <SFML/System/Vector2.hpp>
#include "ISystem.hpp"
#include "Registry.hpp"
#include "EventBus.hpp"
#include "GraphicsManager.hpp"
#include "InputManager.hpp"
#include "SoundManager.hpp"
#include "ResourceManager.hpp"
#include "MessageRegistry.hpp"
#include "ReplicationRegistry.hpp"
#include "NetServer.hpp"
#include "NetClient.hpp"

namespace rengine
{
    struct EngineConfig {
        std::string title = "R-Engine";
        unsigned int width = 800;
        unsigned int height = 600;
        // Gameplay steps per second. Velocities are in pixels per tick.
        unsigned int tickRate = 60;
        bool vsync = true;
        std::filesystem::path assetsRoot = "assets";
        // No window, no input, no audio, no drawing systems: for a dedicated server.
        bool headless = false;
        // Size of the game world, the same on every machine. The window shows
        // all of it whatever its size.
        sf::Vector2f worldSize{800.f, 600.f};
        // Network: client and server must use the same gameId.
        std::uint32_t gameId = 0;
        unsigned int snapshotRate = 30;
        std::chrono::milliseconds interpolationDelay{100};
    };

    enum class SystemStage {
        Tick,  // fixed rate (EngineConfig::tickRate): gameplay
        Frame, // once per rendered frame, after the ticks: animation, interpolation, drawing
    };

    class Engine
    {
    public:
        using UpdateCallback = std::function<void(Engine &)>;

        Engine(EngineConfig config = {});
        ~Engine();

        Engine(Engine const &) = delete;
        Engine &operator=(Engine const &) = delete;

        // Runs until quit(). Each tick: network receive, `update`, tick
        // systems, destroyed entities flushed, network send. Then, unless
        // headless, the frame systems and the display.
        void run(UpdateCallback const &update = {});
        // Thread- and signal-safe.
        void quit();

        void registerSystem(std::unique_ptr<ISystem> system, SystemStage stage = SystemStage::Tick);

        EngineConfig const &getConfig() const { return _config; }
        bool isHeadless() const { return _config.headless; }
        // Ticks run since run() started.
        std::uint64_t getTick() const { return _tick; }
        Registry &getRegistry() { return _registry; }
        EventBus &getEventBus() { return _eventBus; }
        GraphicsManager &getGraphicsManager() { return _graphicsManager; }
        InputManager &getInputManager() { return _inputManager; }
        ResourceManager &getResourceManager() { return _resourcesManager; }
        SoundManager &getSoundManager() { return _soundManager; }
        MessageRegistry &getMessages() { return _messages; }
        ReplicationRegistry &getReplication() { return _replication; }
        NetServer &getNetServer() { return _netServer; }
        NetClient &getNetClient() { return _netClient; }

    private:
        EngineConfig _config;
        Registry _registry;
        EventBus _eventBus;
        MessageRegistry _messages;
        ReplicationRegistry _replication;
        ResourceManager _resourcesManager;
        GraphicsManager _graphicsManager;
        InputManager _inputManager;
        SoundManager _soundManager;
        NetServer _netServer;
        NetClient _netClient;
        std::vector<std::unique_ptr<ISystem>> _tickSystems;
        std::vector<std::unique_ptr<ISystem>> _frameSystems;
        std::uint64_t _tick = 0;
        bool _started = false;
        std::atomic<bool> _running = false;

        void startup();
        void shutdown();
        void tick(UpdateCallback const &update);
        void flushDestroyed();
        void registerDefaultComponents();
        void registerDefaultSystems();
    };
}

#endif /* !ENGINE_HPP_ */
