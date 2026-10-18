/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Main.cpp
*/

#include <iostream>
#include <memory>
#include <string>
#include "Engine.hpp"
#include "Archetypes.hpp"
#include "PlayerShip.hpp"
#include "ScrollingBackground.hpp"
#include "ShipAnimationSystem.hpp"
#include "Shared.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"

namespace
{
    void spawnBackground(rengine::Engine &engine)
    {
        auto &r = engine.getRegistry();
        auto &texture = engine.getResourceManager().getTexture("background.png");
        texture.setRepeated(true);
        float const scale = rtype::WORLD_SIZE.y / texture.getSize().y;

        rengine::entity_t background = r.spawnEntity();
        r.addComponent(background, rengine::Sprite(texture, -10));
        r.addComponent(background, rengine::Transform(0, 0, 0, scale));
        r.addComponent(background, rengine::ScrollingBackground(50));
    }
}

int main(int ac, char **av)
{
    if (ac > 4) {
        std::cerr << "Usage: " << av[0] << " [host] [port] [name]   (default 127.0.0.1 "
                  << rtype::DEFAULT_PORT << " Player)" << std::endl;
        return 84;
    }
    std::string const host = ac > 1 ? av[1] : "127.0.0.1";
    std::string const port = ac > 2 ? av[2] : std::to_string(rtype::DEFAULT_PORT);
    std::string const name = ac > 3 ? av[3] : "Player";

    rengine::Engine engine({.title = "R-Type", .width = 1280, .height = 720,
        .worldSize = rtype::WORLD_SIZE, .gameId = rtype::GAME_ID});
    auto &bus = engine.getEventBus();

    rtype::registerShared(engine);
    rtype::registerArchetypes(engine);
    engine.getRegistry().registerComponent<rtype::PlayerShip>();
    engine.registerSystem(std::make_unique<rtype::ShipAnimationSystem>(), rengine::SystemStage::Frame);
    engine.getInputManager().bind(sf::Keyboard::Key::Space, rtype::actions::Fire);
    spawnBackground(engine);

    int exitCode = 0;
    bus.subscribe<rengine::DisconnectedFromServer>([&engine, &exitCode](auto const &e) {
        std::cerr << "Disconnected from the server: " << rengine::toString(e.reason) << std::endl;
        if (e.reason != rengine::DisconnectReason::Quit)
            exitCode = 84;
        engine.quit();
    });
    bus.subscribe<rengine::NetMessage<rtype::PlayerJoined>>([](auto const &m) {
        std::cout << m.data.name << " joined as player " << m.data.slot + 1 << std::endl;
    });
    bus.subscribe<rengine::NetMessage<rtype::PlayerLeft>>([](auto const &m) {
        std::cout << m.data.name << " left the game (" << rengine::toString(m.data.reason) << ")" << std::endl;
    });

    if (!engine.getNetClient().connect(host, port, name))
        return 84;
    engine.getSoundManager().playMusic("music.wav");
    engine.run();
    return exitCode;
}
