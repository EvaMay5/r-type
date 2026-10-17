/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <memory>
#include "Engine.hpp"
#include "Animation.hpp"
#include "Controllable.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "ControlSystem.hpp"
#include "PositionSystem.hpp"
#include "Life.hpp"
#include "Damages.hpp"
#include "Team.hpp"
#include "KeepInWindow.hpp"
#include "DeathEvent.hpp"
#include "HitBox.hpp"
#include "PlayerShip.hpp"
#include "ShipAnimationSystem.hpp"
#include "OnKeyReleased.hpp"

int main() {
    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 450});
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

    rengine::entity_t player = r.spawnEntity();
    r.addComponent(player, rengine::HitBox(34, 18));
    r.addComponent(player, rengine::Sprite(res.getTexture("assets/player.gif")));
    r.addComponent(player, rengine::Animation(shipAnimations, "idle"));
    r.addComponent(player, rengine::Transform(10, 300));
    r.addComponent(player, rengine::Velocity());
    r.addComponent(player, rengine::Controllable(3));
    r.addComponent(player, rtype::PlayerShip{});
    r.addComponent(player, rengine::Life(3));
    r.addComponent(player, rengine::Team(1));
    r.addComponent(player, rengine::KeepInWindow());

    auto enemyAnimations = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    });

    engine.getEventBus().subscribe<rengine::OnKeyReleased>([&engine, &r, &player, &enemyAnimations](const rengine::OnKeyReleased &e) {
        if (e.event.code == sf::Keyboard::Key::Space) {
            auto const &transforms = engine.getRegistry().getComponents<rengine::Transform>();
            if (player >= transforms.size())
                return;
            auto const &transform = transforms[player];
            if (!transform)
                return;
            rengine::entity_t missile = r.spawnEntity();
            r.addComponent(missile, rengine::Sprite(engine.getRessourceManager().getTexture("assets/enemy.gif")));
            r.addComponent(missile, rengine::Animation(enemyAnimations, "fly"));
            r.addComponent(missile, rengine::Transform(transform->position.x, transform->position.y));
            r.addComponent(missile, rengine::Velocity(2, 0));
            r.addComponent(missile, rengine::HitBox(34, 18));
            r.addComponent(missile, rengine::Damages(1));
            r.addComponent(missile, rengine::Team(1));
            r.addComponent(missile, rengine::KeepInWindow());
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
        r.addComponent(enemy, rengine::KeepInWindow());
        r.addComponent(enemy, rengine::Team(2));
    }

    engine.run();
}