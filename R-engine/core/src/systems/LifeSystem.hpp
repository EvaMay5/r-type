/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** DamageSystem
*/

#ifndef LIFESYSTEM_HPP_
#define LIFESYSTEM_HPP_

#include <list>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Heal.hpp"
#include "Team.hpp"
#include "CollisionEvent.hpp"
#include "DeathEvent.hpp"
#include "Invinsible.hpp"
#include "Projectile.hpp"

#include <iostream>

namespace rengine {
    class LifeSystem : public ISystem
    {
    public:
        LifeSystem(Engine &e)
        {
            e.getEventBus().subscribe<CollisionEvent>([this](const CollisionEvent &event) {
                _collisions.push_front(std::make_pair(event.e1, event.e2));
            });
        };
        ~LifeSystem() = default;

        void operator()(Engine &e) override
        {
            auto &lives = e.getRegistry().getComponents<Life>();
            const auto &teams = e.getRegistry().getComponents<Team>();
            const auto &invinsibles = e.getRegistry().getComponents<Invinsible>();
            const auto &projectiles = e.getRegistry().getComponents<Projectile>();

            while (_collisions.size() != 0) {
                auto e1 = _collisions.back().first;
                auto e2 = _collisions.back().second;
                _collisions.pop_back();

                if (areOnSameTeam(teams, e1, e2) || areBothProjectiles(projectiles, e1, e2))
                    continue;
                // Apply both sides before publishing any death: a DeathEvent handler may destroy
                // the entity (and its Damages) right away, so the other side would take no damage.
                bool const hit1 = isVulnerable(lives, invinsibles, e1);
                bool const hit2 = isVulnerable(lives, invinsibles, e2);
                if (hit1)
                    changeLife(e, lives[e1], e2);
                if (hit2)
                    changeLife(e, lives[e2], e1);
                if (hit1 && lives[e1] && lives[e1]->currentLife == 0)
                    e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = e1});
                if (hit2 && lives[e2] && lives[e2]->currentLife == 0)
                    e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = e2});
            }
        };

    private:
        std::list<std::pair<entity_t, entity_t>> _collisions;

        bool areOnSameTeam(const rengine::SparseArray<rengine::Team> &teams, entity_t e1,
                           entity_t e2)
        {
            if (e1 >= teams.size() || e2 >= teams.size())
                return false;
            auto const &t1 = teams[e1];
            auto const &t2 = teams[e2];

            return t1 && t2 && t1->id == t2->id;
        }

        static bool isVulnerable(const SparseArray<Life> &lives,
                                 const SparseArray<Invinsible> &invinsibles, entity_t entity)
        {
            return entity < lives.size() && lives[entity] &&
                   (entity >= invinsibles.size() || !invinsibles[entity]);
        }

        bool areBothProjectiles(const rengine::SparseArray<rengine::Projectile> &projectiles,
                                entity_t e1, entity_t e2)
        {
            return e1 < projectiles.size() && e2 < projectiles.size() && projectiles[e1] &&
                   projectiles[e2];
        }

        void changeLife(Engine &e, std::optional<rengine::Life> &life, entity_t entity)
        {
            const auto &heals = e.getRegistry().getComponents<Heal>();
            const auto &damages = e.getRegistry().getComponents<Damages>();

            if (entity < heals.size()) {
                const auto &heal = heals[entity];
                if (heal)
                    life->currentLife += heal->amount;
            }
            if (entity < damages.size()) {
                const auto &damage = damages[entity];
                if (damage)
                    life->currentLife -= damage->amount;
            }
            if (life->currentLife < 0)
                life->currentLife = 0;
            if (life->currentLife > life->maxLife)
                life->currentLife = life->maxLife;
        }
    };
}
#endif /* !LIFESYSTEM_HPP_ */
