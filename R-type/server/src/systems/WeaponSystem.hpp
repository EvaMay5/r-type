/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** WeaponSystem
*/

#ifndef WEAPONSYSTEM_HPP_
#define WEAPONSYSTEM_HPP_

#include <vector>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "ActionState.hpp"
#include "Shared.hpp"
#include "Spawner.hpp"
#include "Transform.hpp"
#include "Weapon.hpp"

namespace rtype
{
    // Ships shoot while Fire is held. The action comes from the network
    // (ActionState of the ship's NetOwner), the server decides the missile.
    class WeaponSystem : public rengine::ISystem
    {
    public:
        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &weapons = r.getComponents<Weapon>();
            auto const &actions = r.getComponents<rengine::ActionState>();
            auto const &transforms = r.getComponents<rengine::Transform>();
            std::vector<sf::Vector2f> shots;

            for (std::size_t i = 0; i < weapons.size() && i < actions.size() && i < transforms.size(); ++i) {
                if (!weapons[i] || !actions[i] || !transforms[i])
                    continue;
                if (weapons[i]->ticksLeft > 0)
                    --weapons[i]->ticksLeft;
                if (!actions[i]->isDown(actions::Fire) || weapons[i]->ticksLeft > 0)
                    continue;
                weapons[i]->ticksLeft = weapons[i]->cooldown;
                shots.push_back(transforms[i]->position + sf::Vector2f{33.f, 7.f});
            }
            // Spawned after the loop: spawning may resize the arrays used above.
            for (auto const &position : shots)
                spawn::playerMissile(e, position);
        }
    };
}

#endif /* !WEAPONSYSTEM_HPP_ */
