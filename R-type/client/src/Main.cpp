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
#include "Sprite.hpp"
#include "Transform.hpp"
#include "ScrollingBackground.hpp"
#include "GameClient.hpp"
#include "PlayerShip.hpp"
#include "Protocol.hpp"
#include "InputSendSystem.hpp"
#include "NetworkReceiveSystem.hpp"
#include "RemoteInterpolationSystem.hpp"
#include "ShipAnimationSystem.hpp"

int main(int ac, char **av)
{
    if (ac > 3) {
        std::cerr << "Usage: " << av[0] << " [host] [port]" << std::endl;
        return 84;
    }
    std::string host = ac > 1 ? av[1] : "127.0.0.1";
    std::string port = ac > 2 ? av[2] : std::to_string(rtype::net::DEFAULT_PORT);

    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 450});
    rengine::Registry &r = engine.getRegistry();
    auto &res = engine.getRessourceManager();

    r.registerComponent<rtype::PlayerShip>();

    if (!engine.getNetworkManager().connect(host, port))
        return 84;
    std::cout << "[Client] connecting to " << host << ":" << port << std::endl;

    rtype::GameClient client(engine);

    using rengine::SystemStage;
    engine.registerSystem(std::make_unique<rtype::InputSendSystem>(client), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::NetworkReceiveSystem>(client), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::RemoteInterpolationSystem>(client), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::ShipAnimationSystem>());

    auto &bgTexture = res.getTexture("assets/background.png");
    bgTexture.setRepeated(true);
    float bgScale = 450.f / bgTexture.getSize().y;
    rengine::entity_t background = r.spawnEntity();
    r.addComponent(background, rengine::Sprite(bgTexture, -10));
    r.addComponent(background, rengine::Transform(0, 0, 0, bgScale));
    r.addComponent(background, rengine::ScrollingBackground(50));

    engine.getSoundManager().playMusic("assets/music.wav");

    if (client.isConnected()) {
        engine.getNetworkManager().send(rtype::net::encode(rtype::net::PacketType::Disconnect));
        engine.getNetworkManager().update();
    }
    
    engine.run();
    return 0;
}
