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
    #include "Invincible.hpp"
    #include "DestroyOnCollision.hpp"

namespace rengine
{
    class LifeSystem : public ISystem
    {
        public:
            LifeSystem(Engine &e) {
                e.getEventBus().subscribe<CollisionEvent>([this](const CollisionEvent &event) {
                    _collisions.push_front(std::make_pair(event.e1, event.e2));
                });
            };
            ~LifeSystem() = default;

            void operator()(Engine &e) override {
                auto &r = e.getRegistry();
                const auto &teams = r.getComponents<Team>();
                const auto &destroyOnHit = r.getComponents<DestroyOnCollision>();

                while (_collisions.size() != 0) {
                    auto e1 = _collisions.back().first;
                    auto e2 = _collisions.back().second;
                    _collisions.pop_back();

                    if (!r.isAlive(e1) || !r.isAlive(e2) || areOnSameTeam(teams, e1, e2))
                        continue;
                    // Already dead this tick (e.g. a missile that hit something else).
                    if (r.isMarkedForDestroy(e1) || r.isMarkedForDestroy(e2))
                        continue;
                    hit(e, e1, e2);
                    hit(e, e2, e1);
                    if (e1 < destroyOnHit.size() && destroyOnHit[e1])
                        r.markForDestroy(e1);
                    if (e2 < destroyOnHit.size() && destroyOnHit[e2])
                        r.markForDestroy(e2);
                }
            };

        private:
            std::list<std::pair<entity_t, entity_t>> _collisions;

            // `target` is hit by `source`. DeathEvent is published once, when
            // the life reaches 0.
            void hit(Engine &e, entity_t target, entity_t source) {
                auto &lives = e.getRegistry().getComponents<Life>();
                const auto &invincibles = e.getRegistry().getComponents<Invincible>();

                if (target >= lives.size() || !lives[target] || lives[target]->currentLife == 0)
                    return;
                if (target < invincibles.size() && invincibles[target])
                    return;
                changeLife(e, lives[target], source);
                if (lives[target]->currentLife == 0)
                    e.getEventBus().publish<DeathEvent>(DeathEvent{.entity = target});
            }

            bool areOnSameTeam(const rengine::SparseArray<rengine::Team> &teams, entity_t e1, entity_t e2) {
                if (e1 >= teams.size() || e2 >= teams.size())
                    return false;
                auto const &t1 = teams[e1];
                auto const &t2 = teams[e2];

                return t1 && t2 && t1->id == t2->id;
            }

            void changeLife(Engine &e, std::optional<rengine::Life> &life, entity_t entity) {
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
