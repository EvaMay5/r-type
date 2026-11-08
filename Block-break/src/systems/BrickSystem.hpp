/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** BrickSystem
*/

#ifndef BLOCKBREAK_BRICKSYSTEM_HPP_
#define BLOCKBREAK_BRICKSYSTEM_HPP_

#include <algorithm>
#include <vector>
#include "DeathEvent.hpp"
#include "Engine.hpp"
#include "ISystem.hpp"
#include "Life.hpp"
#include "Sprite.hpp"
#include "Brick.hpp"
#include "Session.hpp"

namespace blockbreak {
    // Scores and removes the bricks the engine's LifeSystem killed, and shows the cracks of
    // the damaged ones: the sprite sheet has 3 columns (intact, cracked, almost broken).
    class BrickSystem : public rengine::ISystem
    {
    public:
        BrickSystem(rengine::Engine &e, Session &session) :
            _session(session)
        {
            e.getEventBus().subscribe<rengine::DeathEvent>(
                [this](rengine::DeathEvent const &event) { _dead.push_back(event.entity); });
        }

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &bricks = r.getComponents<Brick>();

            for (std::size_t i : _dead) {
                if (i < bricks.size() && bricks[i]) {
                    _session.score += bricks[i]->points;
                    r.killEntity(r.entityFromIndex(i));
                }
            }
            _dead.clear();
            showCracks(r);
        }

    private:
        Session &_session;
        std::vector<std::size_t> _dead;

        static void showCracks(rengine::Registry &r)
        {
            auto const &bricks = r.getComponents<Brick>();
            auto const &lives = r.getComponents<rengine::Life>();
            auto &sprites = r.getComponents<rengine::Sprite>();

            for (std::size_t i = 0; i < bricks.size() && i < lives.size() && i < sprites.size();
                 ++i) {
                if (!bricks[i] || !lives[i] || !sprites[i] || !sprites[i]->textureRect)
                    continue;
                int const lost = lives[i]->maxLife - lives[i]->currentLife;
                int const column = lost > 0 && lives[i]->maxLife > 1
                                       ? std::max(1, lost * 2 / (lives[i]->maxLife - 1))
                                       : 0;
                auto &rect = *sprites[i]->textureRect;
                rect.position.x = std::clamp(column, 0, 2) * rect.size.x;
            }
        }
    };
}

#endif /* !BLOCKBREAK_BRICKSYSTEM_HPP_ */
