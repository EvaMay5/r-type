/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.hpp
*/

#ifndef ENGINE_HPP_
    #define ENGINE_HPP_

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include "IModule.hpp"
#include "ISystem.hpp"
#include "Registry.hpp"
#include "EventBus.hpp"
#include "Vector2.hpp"

namespace rengine
{
    struct EngineConfig {
        unsigned int tickRate = 60;
        Vector2f worldSize{1920.f, 1080.f};
    };

    enum class SystemStage {
        Tick,  // fixed rate (EngineConfig::tickRate): gameplay
        Frame, // once per rendered frame, after the ticks: animation, drawing
    };

    // The engine core: ECS, event bus and a fixed-timestep loop. Everything
    // else (network, window, input, sound, resources) is an optional module:
    //
    //     rengine::Engine engine({.tickRate = 60});
    //     engine.addModule<rengine::NetworkManager>();
    //     engine.addModule<rengine::GraphicsManager>(rengine::WindowConfig{.title = "R-Type"});
    //
    // A headless server simply adds no graphics module.
    class Engine
    {
    public:
        using UpdateCallback = std::function<void(Engine &)>;

        Engine(EngineConfig config = {});
        ~Engine();

        Engine(Engine const &) = delete;
        Engine &operator=(Engine const &) = delete;

        // Runs until quit(). Every tick: modules' preTick, `update`, then the
        // tick systems. Once per loop turn: the frame systems.
        void run(UpdateCallback const &update = {});
        void quit();

        void registerSystem(std::unique_ptr<ISystem> system, SystemStage stage = SystemStage::Tick);

        // Constructs a module of type T with (engine, args...). One per type.
        template <class T, class... Args>
        T &addModule(Args &&...args)
        {
            auto const key = std::type_index(typeid(T));
            if (_moduleIndex.contains(key))
                throw std::logic_error(std::string("Engine::addModule: module already added: ") + typeid(T).name());
            auto module = std::make_unique<T>(*this, std::forward<Args>(args)...);
            T &ref = *module;
            _moduleIndex.emplace(key, module.get());
            _modules.push_back(std::move(module));
            return ref;
        }

        // Throws if the module was not added.
        template <class T>
        T &getModule()
        {
            T *module = findModule<T>();
            if (!module)
                throw std::logic_error(std::string("Engine::getModule: module not added: ") + typeid(T).name());
            return *module;
        }

        template <class T>
        T *findModule()
        {
            auto it = _moduleIndex.find(std::type_index(typeid(T)));
            return it == _moduleIndex.end() ? nullptr : static_cast<T *>(it->second);
        }

        template <class T>
        bool hasModule() { return findModule<T>() != nullptr; }

        EngineConfig const &getConfig() const { return _config; }
        Registry &getRegistry() { return _registry; }
        EventBus &getEventBus() { return _eventBus; }
        // Number of ticks run since run() started.
        std::uint64_t getTick() const { return _tick; }
        bool isRunning() const { return _running; }

    private:
        EngineConfig _config;
        Registry _registry;
        EventBus _eventBus;
        std::vector<std::unique_ptr<ISystem>> _tickSystems;
        std::vector<std::unique_ptr<ISystem>> _frameSystems;
        // Declared last: destroyed first, while registry and bus still exist.
        std::vector<std::unique_ptr<IModule>> _modules;
        std::unordered_map<std::type_index, IModule *> _moduleIndex;
        std::uint64_t _tick = 0;
        bool _running = false;

        void tick(UpdateCallback const &update);
        void registerDefaultComponents();
        void registerDefaultSystems();
    };
}

#endif /* !ENGINE_HPP_ */
