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

int main() {
    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 600});
    rengine::Registry &r = engine.getRegistry();

    rengine::entity_t player = r.spawnEntity();
    r.addComponent(player, rengine::Sprite(engine.getRessourceManager().getTexture("assets/player.gif")));
    r.addComponent(player, rengine::SpriteSheet(33, 36, 8, 264, 0));
    r.addComponent(player, rengine::Animator(150));
    r.addComponent(player, rengine::Transform(10, 10));
    r.addComponent(player, rengine::Velocity());
    r.addComponent(player, rengine::Controllable(3));

    engine.run();
}
