/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** CoreSceneBindings
*/

#ifndef CORESCENEBINDINGS_HPP_
#define CORESCENEBINDINGS_HPP_

#include <nlohmann/json.hpp>
#include "SceneManager.hpp"
#include "Vector2.hpp"

namespace rengine {
    // JSON readers of the core components (Transform, Velocity, Life...).
    void registerCoreSceneBindings(SceneManager &scenes);

    // A number n reads as {n, n}, an array as {[0], [1]}, an object as {"x", "y"}.
    Vector2f readVector2(nlohmann::json const &value, Vector2f fallback = {0.f, 0.f});
}

#endif /* !CORESCENEBINDINGS_HPP_ */
