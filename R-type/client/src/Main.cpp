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
#include "EngineStopping.hpp"
#include "NetworkManager.hpp"
#include "ResourceManager.hpp"
#include "GraphicsManager.hpp"
#include "InputManager.hpp"
#include "SoundManager.hpp"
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
#include "LobbySystem.hpp"

int main(int ac, char **av)
{
    if (ac > 3) {
        std::cerr << "Usage: " << av[0] << " [host] [port]" << std::endl;
        return 84;
    }
    std::string host = ac > 1 ? av[1] : "127.0.0.1";
    std::string port = ac > 2 ? av[2] : std::to_string(rtype::net::DEFAULT_PORT);

    rengine::Engine engine({
        .tickRate = rtype::net::TICK_RATE,
        .worldSize = {rtype::net::WORLD_WIDTH, rtype::net::WORLD_HEIGHT},
    });
    auto &network = engine.addModule<rengine::NetworkManager>();
    auto &res = engine.addModule<rengine::ResourceManager>("assets");
    engine.addModule<rengine::GraphicsManager>(
        rengine::WindowConfig{.title = "R-Type", .width = 1600, .height = 900});
    engine.addModule<rengine::InputManager>();
    auto &sound = engine.addModule<rengine::SoundManager>();
    rengine::Registry &r = engine.getRegistry();

    r.registerComponent<rtype::PlayerShip>();

    if (!network.connect(host, port))
        return 84;
    std::cout << "[Client] connecting to " << host << ":" << port << std::endl;

    rtype::GameClient client(engine);

    using rengine::SystemStage;
    engine.registerSystem(std::make_unique<rtype::InputSendSystem>(client), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::NetworkReceiveSystem>(client),
                          SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::RemoteInterpolationSystem>(client),
                          SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::LobbySystem>(client), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::ShipAnimationSystem>());

    rengine::TextureId bgTexture = res.loadTexture("background.png");
    res.getTexture(bgTexture).setRepeated(true);
    float bgScale = rtype::net::WORLD_HEIGHT / res.getTexture(bgTexture).getSize().y;
    rengine::entity_t background = r.spawnEntity();
    r.addComponent(background, rengine::Sprite(bgTexture, -10));
    r.addComponent(background, rengine::Transform(0, 0, 0, bgScale));
    r.addComponent(background, rengine::ScrollingBackground(50));

    sound.playMusic("music.wav");

    engine.getEventBus().subscribe<rengine::EngineStopping>([&](rengine::EngineStopping const &) {
        if (client.isConnected()) {
            network.send(rtype::net::encode(rtype::net::PacketType::Disconnect));
            network.update();
        }
    });
    engine.run();
    return 0;
}
