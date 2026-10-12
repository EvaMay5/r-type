/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.hpp
*/

#ifndef ENGINE_HPP_
    #define ENGINE_HPP_

#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include "ecs/Registry.hpp"
#include "graphics/GraphicsManager.hpp"
#include "input/InputManager.hpp"
#include "network/NetworkManager.hpp"
#include "resources/ResourceManager.hpp"
#include "sound/SoundManager.hpp"

namespace rengine
{
    struct EngineConfig {
        std::string title = "R-Engine";
        unsigned int width = 800;
        unsigned int height = 600;
        unsigned int tickRate = 60;
        bool vsync = true;
        std::filesystem::path assetsRoot = "assets";
    };

    class Engine
    {
    public:
        using UpdateCallback = std::function<void(Engine &)>;
        using System = std::function<void(Engine &)>;

        explicit Engine(EngineConfig config = {});
        ~Engine();

        Engine(Engine const &) = delete;
        Engine &operator=(Engine const &) = delete;

        void startup();
        void shutdown();

        void run(UpdateCallback const &update = {});
        void quit();

        void addSystem(System system);

        EngineConfig const &config() const { return _config; }
        Registry &registry() { return _registry; }
        GraphicsManager &graphics() { return _graphics; }
        InputManager &input() { return _input; }
        ResourceManager &resources() { return _resources; }
        SoundManager &sound() { return _sound; }
        NetworkManager &network() { return _network; }

    private:
        EngineConfig _config;
        Registry _registry;
        ResourceManager _resources;
        GraphicsManager _graphics;
        InputManager _input;
        SoundManager _sound;
        NetworkManager _network;
        std::vector<System> _systems;
        bool _started = false;
        bool _running = false;
    };
}

#endif /* !ENGINE_HPP_ */
