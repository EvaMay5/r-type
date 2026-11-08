/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerScriptBindings
*/

#ifndef SERVERSCRIPTBINDINGS_HPP_
#define SERVERSCRIPTBINDINGS_HPP_

#include "ScriptManager.hpp"
#include "SceneManager.hpp"

namespace rtype {
    class GameServer;

    // Lua functions the server scripts use to spawn entities and query the game.
    void registerServerScriptBindings(rengine::ScriptManager &scripts,
                                      rengine::SceneManager &scenes, GameServer &server);

    // Loads every "*.lua" of the scripts root under its stem name (boss.lua -> "boss").
    bool loadAllScripts(rengine::ScriptManager &scripts);
}

#endif /* !SERVERSCRIPTBINDINGS_HPP_ */
