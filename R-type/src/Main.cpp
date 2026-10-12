/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include "Engine.hpp"
#include "components/Controllable.hpp"
#include "components/Drawable.hpp"
#include "components/Position.hpp"
#include "components/Velocity.hpp"
#include "systems/ControlSystem.hpp"
#include "systems/PositionSystem.hpp"

int main() {
    rengine::Engine engine({.title = "R-Type", .width = 800, .height = 600});
    Registry &r = engine.registry();

    engine.addSystem([](rengine::Engine &e) { ControlSystem{}(e.registry(), e.input()); });
    engine.addSystem([](rengine::Engine &e) { PositionSystem{}(e.registry()); });

    // The movable entity: all four components
    entity_t player = r.spawnEntity();
    r.addComponent(player, Position{400.f, 300.f});
    r.addComponent(player, Velocity{0.f, 0.f});
    r.addComponent(player, Drawable{{40.f, 40.f}, sf::Color::Green});
    r.addComponent(player, Controllable{});

    // Static entities: position + drawable only, no velocity
    for (int i = 0; i < 3; ++i) {
        entity_t wall = r.spawnEntity();
        r.addComponent(wall, Position{100.f + 200.f * i, 100.f});
        r.addComponent(wall, Drawable{{60.f, 60.f}, sf::Color::Red});
    }

    engine.run([](rengine::Engine &e) {
        if (e.input().isKeyPressed(rengine::InputManager::Key::Escape)) {
            e.quit();
        }
    });
}
