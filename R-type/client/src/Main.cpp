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
#include "GameClient.hpp"
#include "Protocol.hpp"
#include "ScrollingBackground.hpp"
#include "ShipAnimationSystem.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"

int main(int ac, char **av)
{
    if (ac > 3 || (ac == 2 && std::string(av[1]) == "-h")) {
        std::cout << "USAGE: " << av[0] << " [host] [port]" << std::endl;
        return ac > 3 ? 84 : 0;
    }
    std::string host = ac > 1 ? av[1] : "127.0.0.1";
    std::string port = ac > 2 ? av[2] : std::to_string(rtype::protocol::DEFAULT_PORT);

    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 450});
    rengine::Registry &r = engine.getRegistry();
    auto &res = engine.getRessourceManager();

    // Set now rather than at run(): assets are loaded both before it (the
    // background) and during it (entities sent by the server).
    res.setRoot(engine.getConfig().assetsRoot);

    rtype::GameClient client(engine);
    engine.registerSystem(std::make_unique<rtype::ShipAnimationSystem>());

    auto &bgTexture = res.getTexture("background.png");
    bgTexture.setRepeated(true);
    float bgScale = 450.f / bgTexture.getSize().y;

    rengine::entity_t background = r.spawnEntity();
    r.addComponent(background, rengine::Sprite(bgTexture, -10));
    r.addComponent(background, rengine::Transform(0, 0, 0, bgScale));
    r.addComponent(background, rengine::ScrollingBackground(50));

    if (!client.connect(host, port))
        return 84;
    engine.getSoundManager().playMusic("music.wav");
    engine.run([&client](rengine::Engine &) { client.update(); });
    client.disconnect();
    return 0;
}
