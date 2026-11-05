/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SceneManager
*/

#include <fstream>
#include <iostream>
#include "SceneManager.hpp"
#include "CoreSceneBindings.hpp"
#include "Engine.hpp"
#include "SceneChanged.hpp"
#include "SceneOwned.hpp"
#include "SceneSystem.hpp"
#include "TimerBehavior.hpp"

using json = nlohmann::json;

rengine::SceneManager::SceneManager(Engine &engine, std::filesystem::path scenesRoot,
                                    std::filesystem::path prefabsRoot) :
    _engine(engine),
    _scenesRoot(std::move(scenesRoot)),
    _prefabsRoot(std::move(prefabsRoot))
{
    _engine.getRegistry().registerComponent<SceneOwned>();
    _engine.registerSystem(std::make_unique<SceneSystem>(*this), SystemStage::PostUpdate);
    registerDefaults();
}

void rengine::SceneManager::registerDefaults()
{
    registerCoreSceneBindings(*this);
    registerBehavior("timer",
                     [](json const &params) { return std::make_unique<TimerBehavior>(params); });
}

void rengine::SceneManager::registerBehavior(std::string const &type, BehaviorFactory factory)
{
    _behaviors.insert_or_assign(type, std::move(factory));
}

void rengine::SceneManager::preTick()
{
    if (!_pending)
        return;
    std::string const name = std::move(*_pending);
    _pending.reset();
    apply(name);
}

void rengine::SceneManager::shutdown()
{
    exitCurrent(false);
    _current.reset();
    _pending.reset();
}

void rengine::SceneManager::changeScene(std::string const &name)
{
    _pending = name;
}

void rengine::SceneManager::emit(std::string const &outcome)
{
    if (_pending || !_current)
        return;
    auto const it = _transitions.find(outcome);
    if (it == _transitions.end() || !it->is_string()) {
        std::cerr << "[Scene] " << *_current << ": no transition for \"" << outcome << "\""
                  << std::endl;
        return;
    }
    changeScene(it->get<std::string>());
}

void rengine::SceneManager::update()
{
    if (!_current || _pending)
        return;
    for (auto &behavior : _active)
        behavior->onUpdate(*this, _engine);
    ++_ticksInScene;
}

void rengine::SceneManager::apply(std::string const &name)
{
    auto const description = readFile(_scenesRoot / (name + ".json"));
    if (!description)
        return;

    // Build everything that can fail before leaving the current scene.
    std::vector<std::unique_ptr<ISceneBehavior>> behaviors;
    json transitions = json::object();
    json entities = json::array();
    try {
        if (!description->is_object())
            throw std::invalid_argument("a scene must be a JSON object");
        entities = description->value("entities", json::array());
        transitions = description->value("transitions", json::object());
        json const list = description->value("behaviors", json::array());
        if (!entities.is_array() || !list.is_array() || !transitions.is_object())
            throw std::invalid_argument(
                "\"entities\" and \"behaviors\" must be arrays, \"transitions\" an object");
        for (auto const &params : list) {
            std::string const type = params.at("type").get<std::string>();
            auto const factory = _behaviors.find(type);
            if (factory == _behaviors.end())
                throw std::invalid_argument("unknown behavior \"" + type + "\"");
            behaviors.push_back(factory->second(params));
        }
    } catch (std::exception const &e) {
        std::cerr << "[Scene] cannot load " << name << ": " << e.what() << std::endl;
        return;
    }

    std::optional<std::string> previous = _current;
    exitCurrent(true);
    _prefabCache.clear(); // prefabs are re-read on each scene change, so they can be edited live
    _current = name;
    _transitions = std::move(transitions);
    _ticksInScene = 0;
    for (auto const &entity : entities)
        spawn(entity, true);
    _active = std::move(behaviors);
    for (auto &behavior : _active)
        behavior->onEnter(*this, _engine);
    std::cout << "[Scene] " << name << std::endl;
    _engine.getEventBus().publish(SceneChanged{.previous = std::move(previous), .current = name});
}

void rengine::SceneManager::exitCurrent(bool killEntities)
{
    for (auto &behavior : _active)
        behavior->onExit(*this, _engine);
    _active.clear();
    if (!killEntities)
        return;

    auto &r = _engine.getRegistry();
    auto const &owned = r.getComponents<SceneOwned>();
    std::vector<std::size_t> doomed;

    for (std::size_t i = 0; i < owned.size(); ++i)
        if (owned[i])
            doomed.push_back(i);
    for (auto i : doomed)
        r.killEntity(r.entityFromIndex(i));
}

std::optional<rengine::entity_t>
rengine::SceneManager::instantiate(std::string const &prefab, json const &components,
                                   bool sceneOwned)
{
    return spawn(json{{"prefab", prefab}, {"components", components}}, sceneOwned);
}

std::optional<rengine::entity_t> rengine::SceneManager::spawn(json const &description,
                                                              bool sceneOwned)
{
    json components = json::object();

    if (!description.is_object()) {
        std::cerr << "[Scene] an entity must be a JSON object" << std::endl;
        return std::nullopt;
    }
    if (auto const it = description.find("prefab"); it != description.end()) {
        auto const prefab = it->is_string() ? loadPrefab(it->get<std::string>()) : std::nullopt;
        if (!prefab)
            return std::nullopt;
        components = prefab->value("components", json::object());
    }
    if (auto const it = description.find("components"); it != description.end())
        components.merge_patch(*it);
    if (!components.is_object()) {
        std::cerr << "[Scene] \"components\" must be a JSON object" << std::endl;
        return std::nullopt;
    }
    for (auto const &[name, params] : components.items()) {
        if (!_readers.contains(name)) {
            std::cerr << "[Scene] unknown component \"" << name << "\"" << std::endl;
            return std::nullopt;
        }
    }

    auto &r = _engine.getRegistry();
    entity_t const entity = r.spawnEntity();
    try {
        for (auto const &[name, params] : components.items())
            _readers.at(name)(r, entity, params);
    } catch (std::exception const &e) {
        std::cerr << "[Scene] bad entity: " << e.what() << std::endl;
        r.killEntity(entity);
        return std::nullopt;
    }
    if (sceneOwned)
        track(entity);
    return entity;
}

void rengine::SceneManager::track(entity_t const &entity)
{
    _engine.getRegistry().addComponent(entity, SceneOwned{});
}

std::optional<json> rengine::SceneManager::loadPrefab(std::string const &name)
{
    if (auto const it = _prefabCache.find(name); it != _prefabCache.end())
        return it->second;
    auto prefab = readFile(_prefabsRoot / (name + ".json"));
    if (!prefab)
        return std::nullopt;
    if (!prefab->is_object()) {
        std::cerr << "[Scene] prefab " << name << " must be a JSON object" << std::endl;
        return std::nullopt;
    }
    _prefabCache.emplace(name, *prefab);
    return prefab;
}

std::optional<json> rengine::SceneManager::readFile(std::filesystem::path const &path) const
{
    std::ifstream file(path);

    if (!file) {
        std::cerr << "[Scene] cannot open " << path.string() << std::endl;
        return std::nullopt;
    }
    try {
        return json::parse(file, nullptr, true, true);
    } catch (json::parse_error const &e) {
        std::cerr << "[Scene] " << path.string() << ": " << e.what() << std::endl;
        return std::nullopt;
    }
}
