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
#include "ResourceId.hpp"
#include "ColorBlindMode.hpp"
#include "ColorBlindFilter.hpp"

namespace rengine {
    class Engine;

    struct WindowConfig
    {
        std::string title = "R-Engine";
        unsigned int width = 1280;
        unsigned int height = 720;
        bool vsync = false;
        ColorBlindMode colorblind = ColorBlindMode::None;
    };

    struct DrawCommand
    {
        TextureId texture;
        std::optional<sf::IntRect> textureRect;
        sf::Vector2f position;
        sf::Angle rotation = sf::radians(0.f);
        sf::Vector2f scale{1.f, 1.f};
        int zIndex = 0;
    };

    class GraphicsManager : public IModule
    {
    public:
        GraphicsManager(Engine &engine, WindowConfig config = {});
        ~GraphicsManager() override = default;

        void startup() override;
        void shutdown() override;
        void endFrame() override;

        void draw(const DrawCommand &command);

        void setTitle(std::string const &title);
        void setColorblindMode(ColorBlindMode mode, bool simulate = false);
        ColorBlindMode getColorblindMode() const;
        sf::RenderWindow &window() { return _window; }

    private:
        Engine &_engine;
        WindowConfig _config;
        sf::RenderWindow _window;
        std::vector<DrawCommand> _commandsQueue;
        sf::Sprite _sprite;
        ColorBlindFilter _colorblind;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
