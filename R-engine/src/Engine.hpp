/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.hpp
*/

#ifndef ENGINE_HPP_
    #define ENGINE_HPP_

#include <array>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include "ISystem.hpp"
#include "Registry.hpp"
#include "EventBus.hpp"
#include "GraphicsManager.hpp"
#include "InputManager.hpp"
#include "NetworkManager.hpp"
#include "SoundManager.hpp"
#include "ResourceManager.hpp"

namespace rengine
{
    struct EngineConfig {
        std::string title = "R-Engine";
        unsigned int width = 800;
        unsigned int height = 600;
        unsigned int tickRate = 60;
        bool vsync = true;
        bool headless = false;
        std::filesystem::path assetsRoot = "assets";
    };
    enum class SystemStage {
        PreUpdate,
        Update,
        PostUpdate,
        Render,
    };

    class Engine
    {
    public:
        using UpdateCallback = std::function<void(Engine &)>;

        Engine(EngineConfig config = {});
        ~Engine();

        Engine(Engine const &) = delete;
        Engine &operator=(Engine const &) = delete;

        void run(UpdateCallback const &update = {});
        void quit();

        void registerSystem(std::unique_ptr<ISystem> system, SystemStage stage = SystemStage::Update);

        EngineConfig const &getConfig() const { return _config; }
        Registry &getRegistry() { return _registry; }
        EventBus &getEventBus() { return _eventBus; }
        GraphicsManager &getGraphicsManager() { return _graphicsManager; }
        InputManager &getInputManager() { return _inputManager; }
        ResourceManager &getRessourceManager() { return _resourcesManager; }
        NetworkManager &getNetworkManager() { return _networkManager; }
        SoundManager &getSoundManager() { return _soundManager; }

    private:
        EngineConfig _config;
        Registry _registry;
        EventBus _eventBus;
        ResourceManager _resourcesManager;
        GraphicsManager _graphicsManager;
        InputManager _inputManager;
        NetworkManager _networkManager;
        SoundManager _soundManager;
        std::array<std::vector<std::unique_ptr<ISystem>>, 4> _systems;
        bool _started = false;
        bool _running = false;

        void startup();
        void shutdown();
        void registerDefaultComponents();
        void registerDefaultSystems();
    };
}

#endif /* !ENGINE_HPP_ */
