/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include "SparseArray.hpp"
#include "Registry.hpp"
#include "Position.hpp"
#include "Velocity.hpp"
#include "Drawable.hpp"
#include "Controllable.hpp"
#include "PositionSystem.hpp"
#include "ControlSystem.hpp"
#include "DrawSystem.hpp"

int main() {
    sf::RenderWindow window(sf::VideoMode(800, 600), "R-Type");
    window.setFramerateLimit(60);

    Registry r;
    r.registerComponent<Position>();
    r.registerComponent<Velocity>();
    r.registerComponent<Drawable>();
    r.registerComponent<Controllable>();

    PositionSystem positionSystem;
    ControlSystem controlSystem;
    DrawSystem drawSystem;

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

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
        }

        controlSystem(r);
        positionSystem(r);

        window.clear();
        drawSystem(r, window);
        window.display();
    }
}