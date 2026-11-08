/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerScriptBindings
*/

#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include "ServerScriptBindings.hpp"
#include "GameServer.hpp"
#include "Invinsible.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "NetState.hpp"
#include "Protocol.hpp"
#include "SceneManager.hpp"

namespace {
    std::optional<rtype::net::EntityType> projectileType(std::string const &kind)
    {
        using rtype::net::EntityType;

        if (kind == "missile")
            return EntityType::EnemyMissile;
        if (kind == "fireball")
            return EntityType::BossFireball;
        if (kind == "orb")
            return EntityType::BossOrb;
        if (kind == "spinner")
            return EntityType::BossSpinner;
        return std::nullopt;
    }
}

void rtype::registerServerScriptBindings(rengine::ScriptManager &scripts, GameServer &server)
{
    sol::state &lua = scripts.lua();
    rengine::Engine &engine = server.getEngine();
    rengine::Registry &r = engine.getRegistry();

    lua.set_function("SpawnEnemyMissile", [&server](float x, float y, float vx, float vy) {
        return server.spawnEnemyMissile(x, y, vx, vy);
    });
    // kind: "missile", "fireball", "orb" or "spinner"; (x, y) is the centre of the projectile.
    lua.set_function("SpawnProjectile",
                     [&server](std::string const &kind, float x, float y, float vx,
                               float vy) -> sol::optional<std::size_t> {
                         auto const type = projectileType(kind);
                         if (!type) {
                             std::cerr << "[Lua] unknown projectile \"" << kind << "\""
                                       << std::endl;
                             return sol::nullopt;
                         }
                         auto const entity = server.spawnProjectile(*type, x, y, vx, vy);
                         return entity ? sol::optional<std::size_t>(*entity) : sol::nullopt;
                     });
    lua.set_function(
        "SpawnEnemy",
        [&engine](std::string const &prefab, float x, float y) -> sol::optional<std::size_t> {
            auto const entity = engine.getModule<rengine::SceneManager>().instantiate(
                prefab,
                {{"Transform", {{"x", x}, {"y", y}}}, {"KillWhenOutOfWindow", {{"margin", 80.f}}}});
            return entity ? sol::optional<std::size_t>(*entity) : sol::nullopt;
        });
    lua.set_function("GetPlayerPositions",
                     [&server] { return sol::as_table(server.playerCenters()); });
    lua.set_function("SetInvincible", [&r](std::size_t e, bool invincible) {
        if (invincible)
            r.addComponent(r.entityFromIndex(e), rengine::Invinsible());
        else
            r.removeComponent<rengine::Invinsible>(r.entityFromIndex(e));
    });
    lua.set_function("SetNetState", [&r](std::size_t e, int value) {
        r.addComponent(r.entityFromIndex(e), NetState{static_cast<std::uint8_t>(value)});
    });
}

bool rtype::loadAllScripts(rengine::ScriptManager &scripts)
{
    std::error_code error;
    bool ok = true;

    for (auto const &file : std::filesystem::directory_iterator(scripts.getRoot(), error)) {
        if (!file.is_regular_file() || file.path().extension() != ".lua")
            continue;
        ok = scripts.loadScript(file.path().stem().string(), file.path().filename()) && ok;
    }
    if (error) {
        std::cerr << "[Server] cannot read " << scripts.getRoot() << ": " << error.message()
                  << std::endl;
        return false;
    }
    return ok;
}
