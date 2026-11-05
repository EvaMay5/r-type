/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** CoreSceneBindings
*/

#include "CoreSceneBindings.hpp"
#include "Damages.hpp"
#include "Heal.hpp"
#include "HitBox.hpp"
#include "Invinsible.hpp"
#include "KeepInWindow.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Life.hpp"
#include "Team.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

using json = nlohmann::json;

rengine::Vector2f rengine::readVector2(json const &value, Vector2f fallback)
{
    if (value.is_number())
        return {value.get<float>(), value.get<float>()};
    if (value.is_array())
        return {value.at(0).get<float>(), value.at(1).get<float>()};
    if (value.is_object())
        return {value.value("x", fallback.x), value.value("y", fallback.y)};
    return fallback;
}

void rengine::registerCoreSceneBindings(SceneManager &scenes)
{
    // { "x": 0, "y": 0, "rotation": 0, "scale": 1 | [sx, sy] }
    scenes.registerComponent<Transform>("Transform", [](json const &p) {
        Transform t;
        t.position = {p.value("x", 0.f), p.value("y", 0.f)};
        t.rotation = p.value("rotation", 0.f);
        if (p.contains("scale"))
            t.scale = readVector2(p.at("scale"), {1.f, 1.f});
        return t;
    });
    // { "x": -2, "y": 0 }
    scenes.registerComponent<Velocity>("Velocity", [](json const &p) {
        return Velocity(p.value("x", 0.f), p.value("y", 0.f));
    });
    // 3 | { "max": 3 }
    scenes.registerComponent<Life>("Life", [](json const &p) {
        return Life(p.is_number() ? p.get<int>() : p.at("max").get<int>());
    });
    // [w, h] | { "size": [w, h], "offset": [x, y] } | { "radius": r }
    scenes.registerComponent<HitBox>("HitBox", [](json const &p) {
        if (p.is_object() && p.contains("radius"))
            return HitBox(p.at("radius").get<float>());
        Vector2f size = readVector2(p.is_object() ? p.at("size") : p);
        Vector2f offset = p.is_object() && p.contains("offset") ? readVector2(p.at("offset"))
                                                                : Vector2f{0.f, 0.f};
        return HitBox(size.x, size.y, offset.x, offset.y);
    });
    // 3 | { "amount": 3 }
    scenes.registerComponent<Damages>("Damages", [](json const &p) {
        return Damages(p.is_number() ? p.get<int>() : p.at("amount").get<int>());
    });
    scenes.registerComponent<Heal>("Heal", [](json const &p) {
        return Heal(p.is_number() ? p.get<int>() : p.at("amount").get<int>());
    });
    // 2 | { "id": 2 }
    scenes.registerComponent<Team>("Team", [](json const &p) {
        return Team(p.is_number() ? p.get<int>() : p.at("id").get<int>());
    });
    // { "margin": 0 }
    scenes.registerComponent<KillWhenOutOfWindow>("KillWhenOutOfWindow", [](json const &p) {
        return KillWhenOutOfWindow{.margin = p.is_object() ? p.value("margin", 0.f) : 0.f};
    });
    scenes.registerComponent<KeepInWindow>("KeepInWindow",
                                           [](json const &) { return KeepInWindow(); });
    scenes.registerComponent<Invinsible>("Invinsible", [](json const &) { return Invinsible(); });
}
