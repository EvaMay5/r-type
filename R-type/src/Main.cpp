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
#include "NetworkTest.hpp"

int main(int ac, char **av) {
    // Network test: see NetworkTest.hpp
    //   ./r-type --server [port]          (default port 4242)
    //   ./r-type --client [host] [port]   (default 127.0.0.1 4242)
    if (ac >= 2 && std::string(av[1]) == "--server")
        return networktest::runServer(static_cast<std::uint16_t>(std::stoi(ac >= 3 ? av[2] : "4242")));
    if (ac >= 2 && std::string(av[1]) == "--client")
        return networktest::runClient(ac >= 3 ? av[2] : "127.0.0.1", ac >= 4 ? av[3] : "4242");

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
