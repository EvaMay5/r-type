/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Spawner
*/

#include "Spawner.hpp"
#include "ActionState.hpp"
#include "Controllable.hpp"
#include "Damages.hpp"
#include "DestroyOnCollision.hpp"
#include "EnemyGun.hpp"
#include "HitBox.hpp"
#include "KeepInWindow.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "Life.hpp"
#include "NetComponents.hpp"
#include "Shared.hpp"
#include "Team.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Weapon.hpp"

namespace
{
    constexpr int PLAYERS = 1;
    constexpr int ENEMIES = 2;
}

rengine::entity_t rtype::spawn::ship(rengine::Engine &engine, rengine::PeerId owner, std::uint8_t slot)
{
    auto &r = engine.getRegistry();
    rengine::entity_t ship = r.spawnEntity();

    r.addComponent(ship, rengine::Replicated{archetype::Ship});
    r.addComponent(ship, rengine::NetOwner{owner});
    r.addComponent(ship, rengine::ActionState{});
    r.addComponent(ship, PlayerSlot{slot});
    r.addComponent(ship, rengine::Transform(40, 80 + slot * 80.f));
    r.addComponent(ship, rengine::Velocity());
    r.addComponent(ship, rengine::Controllable(3));
    r.addComponent(ship, rengine::HitBox(33, 17));
    r.addComponent(ship, rengine::Life(3));
    r.addComponent(ship, rengine::Team(PLAYERS));
    r.addComponent(ship, rengine::KeepInWindow());
    r.addComponent(ship, Weapon{});
    return ship;
}

rengine::entity_t rtype::spawn::playerMissile(rengine::Engine &engine, sf::Vector2f position)
{
    auto &r = engine.getRegistry();
    rengine::entity_t missile = r.spawnEntity();

    r.addComponent(missile, rengine::Replicated{archetype::PlayerMissile});
    r.addComponent(missile, rengine::Transform(position.x, position.y));
    r.addComponent(missile, rengine::Velocity(8, 0));
    r.addComponent(missile, rengine::HitBox(16, 4));
    r.addComponent(missile, rengine::Damages(1));
    r.addComponent(missile, rengine::Team(PLAYERS));
    r.addComponent(missile, rengine::DestroyOnCollision());
    r.addComponent(missile, rengine::KillWhenOutOfWindow{0});
    return missile;
}

rengine::entity_t rtype::spawn::enemy(rengine::Engine &engine, sf::Vector2f position, float speed)
{
    auto &r = engine.getRegistry();
    rengine::entity_t enemy = r.spawnEntity();

    r.addComponent(enemy, rengine::Replicated{archetype::Enemy});
    r.addComponent(enemy, rengine::Transform(position.x, position.y));
    r.addComponent(enemy, rengine::Velocity(-speed, 0));
    r.addComponent(enemy, rengine::HitBox(33, 36));
    r.addComponent(enemy, rengine::Damages(3));
    r.addComponent(enemy, rengine::Life(3));
    r.addComponent(enemy, rengine::Team(ENEMIES));
    r.addComponent(enemy, rengine::KillWhenOutOfWindow{});
    r.addComponent(enemy, EnemyGun{});
    return enemy;
}

rengine::entity_t rtype::spawn::enemyMissile(rengine::Engine &engine, sf::Vector2f position)
{
    auto &r = engine.getRegistry();
    rengine::entity_t missile = r.spawnEntity();

    // Mirrored sprite: it points left, and is drawn left of its position.
    r.addComponent(missile, rengine::Replicated{archetype::EnemyMissile});
    r.addComponent(missile, rengine::Transform(position.x, position.y, 0, -1, 1));
    r.addComponent(missile, rengine::Velocity(-5, 0));
    r.addComponent(missile, rengine::HitBox(16, 4, -16, 0));
    r.addComponent(missile, rengine::Damages(1));
    r.addComponent(missile, rengine::Team(ENEMIES));
    r.addComponent(missile, rengine::DestroyOnCollision());
    r.addComponent(missile, rengine::KillWhenOutOfWindow{0});
    return missile;
}
