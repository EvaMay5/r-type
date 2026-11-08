/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerScriptBindings
*/

#include <algorithm>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>
#include "ServerScriptBindings.hpp"
#include "GameServer.hpp"
#include "Invinsible.hpp"
#include "NetState.hpp"
#include "Protocol.hpp"

namespace {
    sol::optional<std::size_t> toLua(std::optional<std::size_t> entity)
    {
        return entity ? sol::optional<std::size_t>(*entity) : sol::nullopt;
    }

    std::optional<rtype::net::EntityType> projectileKind(std::string const &kind)
    {
        using rtype::net::EntityType;
        if (kind == "missile")
            return EntityType::EnemyMissile;
        if (kind == "fireball")
            return EntityType::BioBossFireball;
        if (kind == "orb")
            return EntityType::BioBossOrb;
        if (kind == "spinner")
            return EntityType::BioBossSpinner;
        if (kind == "rocket")
            return EntityType::Rocket;
        if (kind == "plasma")
            return EntityType::Plasma;
        if (kind == "pod")
            return EntityType::WarshipPod;
        return std::nullopt;
    }
}

void rtype::registerServerScriptBindings(rengine::ScriptManager &scripts,
                                         rengine::SceneManager &scenes, GameServer &server)
{
    sol::state &lua = scripts.lua();
    rengine::Registry &r = server.getEngine().getRegistry();

    lua.set_function("SpawnEnemyMissile", [&server](float x, float y, float vx, float vy) {
        return server.spawnEnemyMissile(x, y, vx, vy);
    });
    lua.set_function("SpawnProjectile", [&server](std::string const &kind, float x, float y,
                                                  float vx, float vy) {
        auto const type = projectileKind(kind);
        if (!type) {
            std::cerr << "[Server] SpawnProjectile: unknown kind \"" << kind << "\"" << std::endl;
            return sol::optional<std::size_t>(sol::nullopt);
        }
        return toLua(server.spawnProjectile(*type, x, y, vx, vy));
    });
    lua.set_function("Instantiate", [&scenes](std::string const &prefab, float x, float y) {
        return toLua(scenes.instantiate(prefab, {{"Transform", {{"x", x}, {"y", y}}}}));
    });
    lua.set_function("SpawnEnemy", [&scenes](std::string const &prefab, float x, float y) {
        return toLua(scenes.instantiate(prefab, {{"Transform", {{"x", x}, {"y", y}}},
                                                 {"KillWhenOutOfWindow", {{"margin", 80.f}}}}));
    });
    lua.set_function("GetPlayerPositions",
                     [&server] { return sol::as_table(server.playerPositions()); });
    lua.set_function("GetPlayerCenters",
                     [&server] { return sol::as_table(server.playerCenters()); });
    lua.set_function("SetInvincible", [&r](std::size_t e, bool on) {
        if (on)
            r.addComponent(r.entityFromIndex(e), rengine::Invinsible());
        else
            r.removeComponent<rengine::Invinsible>(r.entityFromIndex(e));
    });
    lua.set_function("Destroy", [&server](std::size_t e) { server.destroy(e); });
    lua.set_function("Explode", [&server](float x, float y, sol::optional<bool> big) {
        server.scheduleExplosion({x, y}, big.value_or(false));
    });
    lua.set_function("SetNetState", [&r](std::size_t e, std::uint8_t value) {
        r.addComponent(r.entityFromIndex(e), NetState{.value = value});
    });
}

bool rtype::loadAllScripts(rengine::ScriptManager &scripts)
{
    std::error_code error;
    std::vector<std::filesystem::path> files;

    for (auto const &entry : std::filesystem::directory_iterator(scripts.getRoot(), error))
        if (entry.is_regular_file() && entry.path().extension() == ".lua")
            files.push_back(entry.path());
    if (error) {
        std::cerr << "[Server] cannot list " << scripts.getRoot().string() << ": "
                  << error.message() << std::endl;
        return false;
    }
    std::sort(files.begin(), files.end());
    for (auto const &file : files)
        if (!scripts.loadScript(file.stem().string(), file.filename()))
            return false;
    return true;
}
