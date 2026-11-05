/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ScriptManager
*/

#include <stdexcept>
#include "ScriptManager.hpp"
#include "Engine.hpp"
#include "Script.hpp"
#include "ScriptSystem.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Life.hpp"
#include "Team.hpp"
#include "HitBox.hpp"
#include "NetworkIdentity.hpp"

rengine::ScriptManager::ScriptManager(Engine &engine, std::filesystem::path root) :
    _engine(engine),
    _root(std::move(root))
{
    _lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::table, sol::lib::string);
    _engine.getRegistry().registerComponent<Script>();
    _engine.registerSystem(std::make_unique<ScriptSystem>(*this), SystemStage::PreUpdate);
    bindMath();
    bindComponents();
    bindEngine();
}

void rengine::ScriptManager::shutdown()
{
    _scripts.clear();
}

std::filesystem::path rengine::ScriptManager::resolve(std::filesystem::path const &path) const
{
    return _root / path;
}

bool rengine::ScriptManager::loadScript(std::string const &name, std::filesystem::path const &path)
{
    sol::load_result loaded = _lua.load_file(resolve(path).string());

    if (!loaded.valid()) {
        sol::error err = loaded;
        std::cerr << "[ScriptManager] cannot load " << name << ": " << err.what() << std::endl;
        return false;
    }
    _scripts.insert_or_assign(name, loaded.get<sol::protected_function>());
    return true;
}

sol::protected_function &rengine::ScriptManager::getScript(std::string const &name)
{
    auto it = _scripts.find(name);

    if (it == _scripts.end())
        throw std::out_of_range("ScriptManager: unknown script: " + name);
    return it->second;
}

void rengine::ScriptManager::bindMath()
{
    _lua.new_usertype<Vector2f>(
        "Vector2",
        sol::factories([] { return Vector2f{}; }, [](float x, float y) { return Vector2f{x, y}; }),
        "x", &Vector2f::x, "y", &Vector2f::y, sol::meta_function::addition,
        [](Vector2f const &a, Vector2f const &b) { return a + b; }, sol::meta_function::subtraction,
        [](Vector2f const &a, Vector2f const &b) { return a - b; },
        sol::meta_function::multiplication,
        sol::overload([](Vector2f const &v, float k) { return v * k; },
                      [](float k, Vector2f const &v) { return v * k; }),
        sol::meta_function::equal_to, [](Vector2f const &a, Vector2f const &b) { return a == b; });
}

void rengine::ScriptManager::bindComponents()
{
    _lua.new_usertype<Transform>(
        "Transform",
        sol::constructors<Transform(), Transform(float, float), Transform(float, float, float),
                          Transform(float, float, float, float),
                          Transform(float, float, float, float, float)>(),
        "position", &Transform::position, "rotation", &Transform::rotation, "scale",
        &Transform::scale);
    _lua.new_usertype<Velocity>("Velocity", sol::constructors<Velocity(), Velocity(float, float)>(),
                                "x", &Velocity::x, "y", &Velocity::y);
    _lua.new_usertype<Life>("Life", sol::constructors<Life(int)>(), "currentLife",
                            &Life::currentLife, "maxLife", &Life::maxLife);
    _lua.new_usertype<Team>("Team", sol::constructors<Team(int)>(), "id", &Team::id);
    _lua.new_usertype<HitBox>("HitBox",
                              sol::constructors<HitBox(float), HitBox(float, float),
                                                HitBox(float, float, float, float)>(),
                              "size", &HitBox::size, "offset", &HitBox::offset);
    _lua.new_usertype<NetworkIdentity>(
        "NetworkIdentity",
        sol::constructors<NetworkIdentity(), NetworkIdentity(std::uint32_t, std::uint8_t)>(),
        "netId", &NetworkIdentity::netId, "type", &NetworkIdentity::type);
    _lua.new_usertype<Script>("Script", sol::constructors<Script(std::string)>(), "name",
                              &Script::name);
    bindComponent<Transform>("Transform");
    bindComponent<Velocity>("Velocity");
    bindComponent<Life>("Life");
    bindComponent<Team>("Team");
    bindComponent<HitBox>("HitBox");
    bindComponent<NetworkIdentity>("NetworkIdentity");
    bindComponent<Script>("Script");
}

void rengine::ScriptManager::bindEngine()
{
    Registry &r = _engine.getRegistry();

    _lua.set_function("Spawn", [&r] { return static_cast<std::size_t>(r.spawnEntity()); });
    _lua.set_function("Kill", [&r](std::size_t e) { r.killEntity(r.entityFromIndex(e)); });
    _lua.set_function("Quit", [this] { _engine.quit(); });
    _lua.set_function("GetTick", [this] { return _engine.getTick(); });
    _lua.set_function("GetWorldSize", [this] { return _engine.getConfig().worldSize; });
    _lua.set_function("LoadScript", [this](std::string const &name, std::string const &path) {
        return loadScript(name, path);
    });
    _lua.set_function("RunScript", [this](std::string const &name, sol::variadic_args args) {
        return runScript(name, args);
    });
}
