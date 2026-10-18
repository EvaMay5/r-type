/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <memory>
#include <iostream>
#include "Engine.hpp"
#include "Animation.hpp"
#include "Controllable.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "ControlSystem.hpp"
#include "PositionSystem.hpp"
#include "Animation.hpp"
#include "NetworkTest.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Team.hpp"
#include "KeepInWindow.hpp"
#include "DeathEvent.hpp"
#include "HitBox.hpp"
#include "PlayerShip.hpp"
#include "ShipAnimationSystem.hpp"
#include "ScrollingBackground.hpp"
#include "OnKeyReleased.hpp"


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
    auto &res = engine.getRessourceManager();

    r.registerComponent<rtype::PlayerShip>();
    engine.registerSystem(std::make_unique<rtype::ShipAnimationSystem>());

    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    constexpr int SHIP_ROW = 1;
    auto shipAnimations = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"idle",     rengine::AnimationClip(SHIP_W, SHIP_H, {{2, SHIP_ROW}}, 0)},
        {"tiltUp",   rengine::AnimationClip(SHIP_W, SHIP_H, {{3, SHIP_ROW}, {4, SHIP_ROW}}, 300, false)},
        {"tiltDown", rengine::AnimationClip(SHIP_W, SHIP_H, {{1, SHIP_ROW}, {0, SHIP_ROW}}, 300, false)},
    });

    engine.getEventBus().subscribe<rengine::DeathEvent>([&r](const rengine::DeathEvent &e) {
        r.killEntity(e.entity);
    });

    auto &bgTexture = res.getTexture("assets/background.png");
    bgTexture.setRepeated(true);
    float bgScale = 450.f / bgTexture.getSize().y;

    rengine::entity_t background = r.spawnEntity();
    r.addComponent(background, rengine::Sprite(bgTexture, -10));
    r.addComponent(background, rengine::Transform(0, 0, 0, bgScale));
    r.addComponent(background, rengine::ScrollingBackground(50));

    rengine::entity_t player = r.spawnEntity();
    r.addComponent(player, rengine::HitBox(34, 18));
    r.addComponent(player, rengine::Sprite(res.getTexture("assets/player.gif")));
    r.addComponent(player, rengine::Animation(shipAnimations, "idle"));
    r.addComponent(player, rengine::Transform(10, 300));
    r.addComponent(player, rengine::Velocity());
    r.addComponent(player, rengine::Controllable(2));
    r.addComponent(player, rtype::PlayerShip{});
    r.addComponent(player, rengine::Life(3));
    r.addComponent(player, rengine::Team(1));
    r.addComponent(player, rengine::KeepInWindow());

    auto enemyAnimations = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    });

    auto &shootSound = res.getSoundBuffer("assets/CMN.BD_00013.wav");
    engine.getEventBus().subscribe<rengine::OnKeyReleased>([&engine, &r, &player, &enemyAnimations, &shootSound](const rengine::OnKeyReleased &e) {
        if (e.event.code == sf::Keyboard::Key::Space) {
            auto const &transforms = engine.getRegistry().getComponents<rengine::Transform>();
            auto const &sprites = engine.getRegistry().getComponents<rengine::Sprite>();
            if (player >= transforms.size() || player >= sprites.size())
                return;
            auto const &transform = transforms[player];
            auto const &sprite = sprites[player];
            if (!transform || !sprite)
                return;
            rengine::entity_t missile = r.spawnEntity();
            const auto size = sprite->textureRect->size;
            r.addComponent(missile, rengine::Sprite(engine.getRessourceManager().getTexture("missile.png")));
            r.addComponent(missile, rengine::Transform(transform->position.x + size.x, transform->position.y + size.y / 2));
            r.addComponent(missile, rengine::Velocity(7, 0));
            r.addComponent(missile, rengine::HitBox(16, 4));
            r.addComponent(missile, rengine::Damages(1));
            engine.getSoundManager().play({.buffer = shootSound, .volume = 20.f, .pitch = 1.2f});
            r.addComponent(missile, rengine::Team(1));
            r.addComponent(missile, rengine::KillWhenOutOfWindow());
        }
    });

    for (int i = 0; i < 3; ++i) {
        rengine::entity_t enemy = r.spawnEntity();
        r.addComponent(enemy, rengine::Sprite(res.getTexture("assets/enemy.gif")));
        r.addComponent(enemy, rengine::Animation(enemyAnimations, "fly"));
        r.addComponent(enemy, rengine::Transform(800 + i * 80, 100 + i * 100));
        r.addComponent(enemy, rengine::Velocity(-2, 0));
        r.addComponent(enemy, rengine::Damages(3));
        r.addComponent(enemy, rengine::Life(3));
        r.addComponent(enemy, rengine::HitBox(36, 36));
        r.addComponent(enemy, rengine::Team(2));
    }

    engine.getSoundManager().playMusic("assets/music.wav");

    engine.run();
}
