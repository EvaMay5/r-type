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
#include "SceneManager.hpp"
#include "ClientSceneBindings.hpp"
#include "GameClient.hpp"
#include "PlayerShip.hpp"
#include "BossVisual.hpp"
#include "HitFlash.hpp"
#include "ChargeVisual.hpp"
#include "ChargeVisualSystem.hpp"
#include "Protocol.hpp"
#include "InputSendSystem.hpp"
#include "NetworkReceiveSystem.hpp"
#include "RemoteInterpolationSystem.hpp"
#include "ShipAnimationSystem.hpp"
#include "BossAnimationSystem.hpp"
#include "StateAnimationSystem.hpp"
#include "HitFlashSystem.hpp"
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
    engine.addModule<rengine::ResourceManager>("assets");
    engine.addModule<rengine::GraphicsManager>(
        rengine::WindowConfig{.title = "R-Type", .width = 1600, .height = 900});
    engine.addModule<rengine::InputManager>();
    engine.addModule<rengine::SoundManager>();
    auto &scenes =
        engine.addModule<rengine::SceneManager>("assets/scenes/client", "assets/prefabs/client");
    rengine::registerClientSceneBindings(scenes, engine);
    rengine::Registry &r = engine.getRegistry();

    r.registerComponent<rtype::PlayerShip>();
    r.registerComponent<rtype::BossVisual>();
    r.registerComponent<rtype::HitFlash>();
    r.registerComponent<rtype::ChargeLevel>();
    r.registerComponent<rtype::ChargeGlow>();
    r.registerComponent<rtype::StateAnimation>();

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
    engine.registerSystem(std::make_unique<rtype::BossAnimationSystem>());
    engine.registerSystem(std::make_unique<rtype::StateAnimationSystem>());
    engine.registerSystem(std::make_unique<rtype::HitFlashSystem>());
    engine.registerSystem(std::make_unique<rtype::ChargeVisualSystem>(
        client.chargeTexture(), client.chargeGlowAnimations()));

    engine.getEventBus().subscribe<rengine::EngineStopping>([&](rengine::EngineStopping const &) {
        if (client.isConnected()) {
            network.send(rtype::net::encode(rtype::net::PacketType::Disconnect));
            network.update();
        }
    });
    engine.run();
    return 0;
}
