/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#ifndef GRAPHICSMANAGER_HPP_
#define GRAPHICSMANAGER_HPP_

#include <optional>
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

        sf::RenderWindow &window() { return *_window; }
        bool isOpen() const { return _window && _window->isOpen(); }

    private:
        Engine &_engine;
        std::optional<sf::RenderWindow> _window;
        std::optional<sf::Sprite> _sprite;
        std::vector<DrawCommand> _commandsQueue;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
