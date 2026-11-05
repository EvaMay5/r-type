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

    // Loads scenes described in JSON files and switches between them.
    //
    //   scenesRoot/<name>.json  { "entities": [...], "behaviors": [...], "transitions": {...} }
    //   prefabsRoot/<name>.json { "components": { "<Component>": <params>, ... } }
    //
    // What the JSON may contain is open: modules and games register component readers
    // (name -> component) and behavior factories (type -> ISceneBehavior).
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

        // "<name>": <params> in a "components" object adds reader(params) to the entity.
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

        // { "type": "<type>", ... } in a "behaviors" array builds factory(that object).
        void registerBehavior(std::string const &type, BehaviorFactory factory);
        bool hasBehavior(std::string const &type) const { return _behaviors.contains(type); }

        // Requests a scene change, applied at the start of the next tick.
        void changeScene(std::string const &name);
        // Reports what happened in the scene ("won", "lost"...): the current scene's
        // "transitions" object maps it to the next scene. Ignored if a change is pending.
        void emit(std::string const &outcome);

        // Spawns a prefab. `components` is merged over the prefab's own "components" object
        // (RFC 7396 merge patch: a key set to null removes that component).
        // A scene-owned entity dies with the current scene.
        std::optional<entity_t> instantiate(std::string const &prefab,
                                            json const &components = json::object(),
                                            bool sceneOwned = true);
        // Spawns an entity from a { "prefab"?: ..., "components"?: {...} } description.
        std::optional<entity_t> spawn(json const &description, bool sceneOwned = true);
        // Makes an entity spawned by code die with the current scene.
        void track(entity_t const &entity);

        std::optional<std::string> const &current() const { return _current; }
        std::optional<std::string> const &pending() const { return _pending; }
        std::uint64_t ticksInScene() const { return _ticksInScene; }

        // Runs the active behaviors' onUpdate (called by SceneSystem every tick).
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
