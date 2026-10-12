/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#ifndef GRAPHICSMANAGER_HPP_
#define GRAPHICSMANAGER_HPP_

#include <SFML/Graphics/RenderWindow.hpp>

namespace rengine
{
    class Engine;

    class GraphicsManager
    {
    public:
        explicit GraphicsManager(Engine &engine) : _engine(engine) {}

        void startup();
        void shutdown();
        void draw();

        sf::RenderWindow &window() { return _window; }

    private:
        Engine &_engine;
        sf::RenderWindow _window;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
