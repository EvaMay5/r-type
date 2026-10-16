/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include "Engine.hpp"
#include "Controllable.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "ControlSystem.hpp"
#include "PositionSystem.hpp"
#include "SpriteSheet.hpp"
#include "Animator.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "DeathEvent.hpp"
#include "HitBox.hpp"

int main() {
    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 450});
    rengine::Registry &r = engine.getRegistry();

    engine.getEventBus().subscribe<rengine::DeathEvent>([&r](const rengine::DeathEvent &e) {
        r.killEntity(e.entity);
    });

    rengine::entity_t player = r.spawnEntity();
    r.addComponent(player, rengine::Sprite(engine.getRessourceManager().getTexture("assets/player.gif"), 0, 17, 34, 18));
    // r.addComponent(player, rengine::SpriteSheet(33, 36, 8, 264, 0));
    // r.addComponent(player, rengine::Animator(150));
    r.addComponent(player, rengine::Transform(10, 300));
    r.addComponent(player, rengine::Velocity());
    r.addComponent(player, rengine::Controllable(3));
    r.addComponent(player, rengine::Life(3));
    r.addComponent(player, rengine::HitBox(34, 18));

    rengine::entity_t enemy = r.spawnEntity();
    r.addComponent(enemy, rengine::Sprite(engine.getRessourceManager().getTexture("assets/enemy.gif")));
    r.addComponent(enemy, rengine::SpriteSheet(33, 36, 8, 0, 0));
    r.addComponent(enemy, rengine::Animator(100));
    r.addComponent(enemy, rengine::Transform(800, 300));
    r.addComponent(enemy, rengine::Velocity(-2, 0));
    r.addComponent(enemy, rengine::HitBox(33, 36));
    r.addComponent(enemy, rengine::Damages(3));

    engine.run();
}