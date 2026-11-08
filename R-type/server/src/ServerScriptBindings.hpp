/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerScriptBindings
*/

#ifndef SERVERSCRIPTBINDINGS_HPP_
#define SERVERSCRIPTBINDINGS_HPP_

#include "ScriptManager.hpp"

namespace rtype {
    class GameServer;

    // Lua functions of the game server (projectiles, players, boss helpers).
    void registerServerScriptBindings(rengine::ScriptManager &scripts, GameServer &server);

    // Loads every "*.lua" file of the scripts root, named after its stem ("boss.lua" -> "boss").
    bool loadAllScripts(rengine::ScriptManager &scripts);
}

#endif /* !SERVERSCRIPTBINDINGS_HPP_ */
