/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Engine.hpp
*/

#ifndef ENGINE_HPP_
#define ENGINE_HPP_

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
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

namespace rengine {
    struct EngineConfig
    {
        unsigned int tickRate = 60;
        Vector2f worldSize{1920.f, 1080.f};
    };

    enum class SystemStage
    {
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
        void step();
        void quit();

        void registerSystem(std::unique_ptr<ISystem> system,
                            SystemStage stage = SystemStage::Update);

        template <class T, class... Args>
        T &addModule(Args &&...args)
        {
            auto const key = std::type_index(typeid(T));
            if (_moduleIndex.contains(key))
                throw std::logic_error(std::string("Engine::addModule: module already added: ") +
                                       typeid(T).name());
            auto module = std::make_unique<T>(*this, std::forward<Args>(args)...);
            T &ref = *module;
            _moduleIndex.emplace(key, std::ref<IModule>(ref));
            _modules.push_back(std::move(module));
            return ref;
        }

        template <class T>
        T &getModule()
        {
            auto module = findModule<T>();
            if (!module)
                throw std::logic_error(std::string("Engine::getModule: module not added: ") +
                                       typeid(T).name());
            return module->get();
        }

        template <class T>
        std::optional<std::reference_wrapper<T>> findModule()
        {
            auto it = _moduleIndex.find(std::type_index(typeid(T)));
            if (it == _moduleIndex.end())
                return std::nullopt;
            return std::ref(static_cast<T &>(it->second.get()));
        }

        template <class T>
        bool hasModule()
        {
            return findModule<T>().has_value();
        }

        EngineConfig const &getConfig() const { return _config; }
        Registry &getRegistry() { return _registry; }
        EventBus &getEventBus() { return _eventBus; }
        std::uint64_t getTick() const { return _tick; }
        bool isRunning() const { return _running; }

    private:
        EngineConfig _config;
        EventBus _eventBus;
        Registry _registry;
        std::array<std::vector<std::unique_ptr<ISystem>>, 4> _systems;
        std::vector<std::unique_ptr<IModule>> _modules;
        std::unordered_map<std::type_index, std::reference_wrapper<IModule>> _moduleIndex;
        std::uint64_t _tick = 0;
        bool _running = false;

        void tick(UpdateCallback const &update);
        void registerDefaultComponents();
        void registerDefaultSystems();
    };
}

#endif /* !ENGINE_HPP_ */
