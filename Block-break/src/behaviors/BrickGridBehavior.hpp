/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** BrickGridBehavior
*/

#ifndef BLOCKBREAK_BRICKGRIDBEHAVIOR_HPP_
#define BLOCKBREAK_BRICKGRIDBEHAVIOR_HPP_

#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "CoreSceneBindings.hpp"
#include "ISceneBehavior.hpp"
#include "SceneManager.hpp"

namespace blockbreak {
    // Spawns a level's bricks from a text grid: one character per cell, each mapped to a
    // prefab by "legend"; any other character (like '.') is an empty cell.
    //
    //   {"type": "brickGrid", "origin": [42, 90], "spacing": [100, 36],
    //    "legend": {"r": "brick-red"}, "rows": ["rr..rr", ".rrrr."]}
    class BrickGridBehavior : public rengine::ISceneBehavior
    {
    public:
        explicit BrickGridBehavior(nlohmann::json const &params) :
            _origin(rengine::readVector2(params.at("origin"))),
            _spacing(rengine::readVector2(params.at("spacing"))),
            _legend(params.at("legend").get<std::map<std::string, std::string>>()),
            _rows(params.at("rows").get<std::vector<std::string>>())
        {}

        void onEnter(rengine::SceneManager &scenes, rengine::Engine &) override
        {
            for (std::size_t row = 0; row < _rows.size(); ++row) {
                for (std::size_t col = 0; col < _rows[row].size(); ++col) {
                    auto const prefab = _legend.find(std::string(1, _rows[row][col]));
                    if (prefab == _legend.end())
                        continue;
                    scenes.instantiate(
                        prefab->second,
                        {{"Transform",
                          {{"x", _origin.x + static_cast<float>(col) * _spacing.x},
                           {"y", _origin.y + static_cast<float>(row) * _spacing.y}}}});
                }
            }
        }

    private:
        rengine::Vector2f _origin;
        rengine::Vector2f _spacing;
        std::map<std::string, std::string> _legend;
        std::vector<std::string> _rows;
    };
}

#endif /* !BLOCKBREAK_BRICKGRIDBEHAVIOR_HPP_ */
