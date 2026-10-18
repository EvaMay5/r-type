/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#ifndef GRAPHICSMANAGER_HPP_
#define GRAPHICSMANAGER_HPP_

#include <string>
#include <SFML/Graphics.hpp>
#include "IModule.hpp"

namespace rengine
{
    class Engine;

    struct WindowConfig {
        std::string title = "R-Engine";
        // Window size in pixels. The view always shows the whole world
        // (EngineConfig::worldSize), scaled to fit the window.
        unsigned int width = 1280;
        unsigned int height = 720;
        bool vsync = false;
    };

    struct DrawCommand {
        std::reference_wrapper<const sf::Texture> texture;
        std::optional<sf::IntRect> textureRect;
        sf::Vector2f position;
        sf::Angle rotation = sf::radians(0.f);
        sf::Vector2f scale{1.f, 1.f};
        int zIndex = 0;
    };

    // Graphics module: the window and sprite rendering. Requires the
    // ResourceManager module. Registers Sprite, Animation and
    // ScrollingBackground, and the frame systems BackgroundScroll, Animation
    // and Draw. Draw commands queued during the frame are drawn in endFrame().
    class GraphicsManager : public IModule
    {
    public:
        GraphicsManager(Engine &engine, WindowConfig config = {});
        ~GraphicsManager() override = default;

        void startup() override;
        void shutdown() override;
        void endFrame() override;

        void draw(const DrawCommand& command);

        void setTitle(std::string const &title);
        sf::RenderWindow &window() { return _window; }

    private:
        Engine &_engine;
        WindowConfig _config;
        sf::RenderWindow _window;
        std::vector<DrawCommand> _commandsQueue;
        sf::Sprite _sprite;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
