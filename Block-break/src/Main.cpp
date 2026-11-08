/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** Main
*/

#include <iostream>
#include <memory>
#include <string>
#include "Engine.hpp"
#include "ResourceManager.hpp"
#include "GraphicsManager.hpp"
#include "InputManager.hpp"
#include "SoundManager.hpp"
#include "SceneManager.hpp"
#include "ClientSceneBindings.hpp"
#include "OnKeyPressed.hpp"
#include "BlockBreakBindings.hpp"
#include "Config.hpp"
#include "Session.hpp"
#include "Ball.hpp"
#include "Brick.hpp"
#include "Centered.hpp"
#include "Hud.hpp"
#include "Paddle.hpp"
#include "BallSystem.hpp"
#include "BrickSystem.hpp"
#include "CenterTextSystem.hpp"
#include "HudSystem.hpp"
#include "PaddleControlSystem.hpp"

int main(int ac, char **av)
{
    if (ac > 2) {
        std::cerr << "Usage: " << av[0] << " [scene]" << std::endl;
        return 84;
    }
    using rengine::SystemStage;
    blockbreak::Session session;

    rengine::Engine engine({
        .tickRate = blockbreak::TICK_RATE,
        .worldSize = {blockbreak::WORLD_WIDTH, blockbreak::WORLD_HEIGHT},
    });
    engine.addModule<rengine::ResourceManager>("assets");
    engine.addModule<rengine::GraphicsManager>(
        rengine::WindowConfig{.title = "Block Break", .width = 1280, .height = 720});
    engine.addModule<rengine::InputManager>();
    engine.addModule<rengine::SoundManager>();
    auto &scenes = engine.addModule<rengine::SceneManager>("assets/block-break/scenes",
                                                           "assets/block-break/prefabs");

    auto &r = engine.getRegistry();
    r.registerComponent<blockbreak::Paddle>();
    r.registerComponent<blockbreak::Ball>();
    r.registerComponent<blockbreak::Brick>();
    r.registerComponent<blockbreak::Hud>();
    r.registerComponent<blockbreak::Centered>();
    rengine::registerClientSceneBindings(scenes, engine);
    blockbreak::registerBlockBreakBindings(scenes, session);

    engine.registerSystem(std::make_unique<blockbreak::PaddleControlSystem>(),
                          SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<blockbreak::BallSystem>(engine, session));
    engine.registerSystem(std::make_unique<blockbreak::BrickSystem>(engine, session));
    engine.registerSystem(std::make_unique<blockbreak::HudSystem>(session),
                          SystemStage::PostUpdate);
    engine.registerSystem(std::make_unique<blockbreak::CenterTextSystem>(),
                          SystemStage::PostUpdate);

    engine.getEventBus().subscribe<rengine::OnKeyPressed>(
        [&engine](rengine::OnKeyPressed const &e) {
            if (e.event.code == rengine::InputManager::Key::Escape)
                engine.quit();
        });

    scenes.changeScene(ac > 1 ? av[1] : "title");
    engine.run();
    return 0;
}
