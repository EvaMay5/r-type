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

int main() {
    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 600});
    rengine::Registry &r = engine.getRegistry();

    rengine::entity_t player = r.spawnEntity();
    r.addComponent(player, rengine::Transform{
        .position{10.f, 10.f}
    });
    r.addComponent(player, rengine::Velocity{0.f, 0.f});
    r.addComponent(player, rengine::Sprite{
        .texture = "player.png",
        .textureRect = {{0, 0}, {100, 100}},
    });
    r.addComponent(player, rengine::Controllable{});

    // start the music on the first frame (the assets folder is ready only after startup)
    bool musicStarted = false;
    engine.run([&musicStarted](rengine::Engine &e) {
        if (!musicStarted) {
            e.getSoundManager().playMusic("music.wav");
            musicStarted = true;
        }
    });
}
