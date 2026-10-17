/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#ifndef GRAPHICSMANAGER_HPP_
#define GRAPHICSMANAGER_HPP_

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

        sf::RenderWindow &window() { return _window; }
        void moveCamera(sf::Vector2f pos) {_camera.move(pos);}

    private:
        Engine &_engine;
        sf::RenderWindow _window;
        sf::View _camera;
        std::vector<DrawCommand> _commandsQueue;
        sf::Sprite _sprite;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
