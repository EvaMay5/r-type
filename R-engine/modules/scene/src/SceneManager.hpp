/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SceneManager
*/

#ifndef SCENEMANAGER_HPP_
#define SCENEMANAGER_HPP_

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <nlohmann/json.hpp>
#include "Entity.hpp"
#include "IModule.hpp"
#include "ISceneBehavior.hpp"
#include "Registry.hpp"

namespace rengine {
    class Engine;

    class SceneManager : public IModule
    {
    public:
        using json = nlohmann::json;
        using BehaviorFactory = std::function<std::unique_ptr<ISceneBehavior>(json const &)>;

        SceneManager(Engine &engine, std::filesystem::path scenesRoot = "assets/scenes",
                     std::filesystem::path prefabsRoot = "assets/prefabs");

        void preTick() override;
        void shutdown() override;

        void setScenesRoot(std::filesystem::path root) { _scenesRoot = std::move(root); }
        void setPrefabsRoot(std::filesystem::path root) { _prefabsRoot = std::move(root); }

        template <class C>
        void registerComponent(std::string const &name, std::function<C(json const &)> reader)
        {
            _readers.insert_or_assign(
                name, [reader = std::move(reader)](Registry &r, entity_t const &e,
                                                   json const &params) {
                    r.getComponents<C>().insertAt(e, reader(params));
                });
        }
        bool hasComponent(std::string const &name) const { return _readers.contains(name); }

        void registerBehavior(std::string const &type, BehaviorFactory factory);
        bool hasBehavior(std::string const &type) const { return _behaviors.contains(type); }

        void changeScene(std::string const &name);
        void emit(std::string const &outcome);

        std::optional<entity_t> instantiate(std::string const &prefab,
                                            json const &components = json::object(),
                                            bool sceneOwned = true);
        std::optional<entity_t> spawn(json const &description, bool sceneOwned = true);
        void track(entity_t const &entity);

        std::optional<std::string> const &current() const { return _current; }
        std::optional<std::string> const &pending() const { return _pending; }
        std::uint64_t ticksInScene() const { return _ticksInScene; }

        void update();

    private:
        Engine &_engine;
        std::filesystem::path _scenesRoot;
        std::filesystem::path _prefabsRoot;
        std::unordered_map<std::string,
                           std::function<void(Registry &, entity_t const &, json const &)>>
            _readers;
        std::unordered_map<std::string, BehaviorFactory> _behaviors;
        std::unordered_map<std::string, json> _prefabCache;

        std::optional<std::string> _current;
        std::optional<std::string> _pending;
        json _transitions = json::object();
        std::vector<std::unique_ptr<ISceneBehavior>> _active;
        std::uint64_t _ticksInScene = 0;

        void apply(std::string const &name);
        void exitCurrent(bool killEntities);
        std::optional<json> readFile(std::filesystem::path const &path) const;
        std::optional<json> loadPrefab(std::string const &name);
        void registerDefaults();
    };
}

#endif /* !SCENEMANAGER_HPP_ */
