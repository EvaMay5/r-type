/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#ifndef GRAPHICSMANAGER_HPP_
#define GRAPHICSMANAGER_HPP_

#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>

namespace rengine
{
    class Engine;

    struct DrawCommand {
        std::reference_wrapper<const sf::Texture> texture;
        std::optional<sf::IntRect> textureRect;
        sf::Vector2f position;
        sf::Angle rotation = sf::radians(0.f);
        sf::Vector2f scale{1.f, 1.f};
        int zIndex = 0;
    };

    class GraphicsManager
    {
    public:
        GraphicsManager(Engine &engine);
        ~GraphicsManager() = default;

        void startup();
        void shutdown();

        void clear();
        void draw(const DrawCommand& command);
        void display();

        // Only valid after startup(): a headless engine never creates a window
        // (nor the OpenGL context that comes with it).
        sf::RenderWindow &window() { return *_window; }
        bool hasWindow() const { return _window.has_value(); }

    private:
        Engine &_engine;
        std::optional<sf::RenderWindow> _window;
        std::vector<DrawCommand> _commandsQueue;
        std::optional<sf::Sprite> _sprite;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
