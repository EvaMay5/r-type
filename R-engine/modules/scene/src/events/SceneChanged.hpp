/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SceneChanged
*/

#ifndef SCENECHANGED_HPP_
#define SCENECHANGED_HPP_

#include <optional>
#include <string>

namespace rengine {
    // Published once a new scene is entered (its entities spawned, its behaviors started).
    struct SceneChanged
    {
        std::optional<std::string> previous;
        std::string current;
    };
}

#endif /* !SCENECHANGED_HPP_ */
