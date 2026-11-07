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
        unsigned int width = 1280;
        unsigned int height = 720;
        bool vsync = false;
    };

    struct DrawCommand {
        virtual ~DrawCommand() = default;
        int zIndex = 0;
    };
    struct SpriteDrawCommand : public DrawCommand {
        SpriteDrawCommand(std::reference_wrapper<const sf::Texture> texture, std::optional<sf::IntRect> rect,
            sf::Vector2f pos, sf::Angle rotation, sf::Vector2f scale) : texture(texture),
            textureRect(rect), position(pos), rotation(rotation), scale(scale) {};

        std::reference_wrapper<const sf::Texture> texture;
        std::optional<sf::IntRect> textureRect;
        sf::Vector2f position;
        sf::Angle rotation = sf::radians(0.f);
        sf::Vector2f scale{1.f, 1.f};
    };

    struct TextDrawCommand : public DrawCommand {
        TextDrawCommand(std::reference_wrapper<const sf::Font> font, std::string str, sf::Vector2f pos, int size) :
            font(font), str(str), position(pos), size(size) {};
        std::reference_wrapper<const sf::Font> font;
        std::string str;
        sf::Vector2f position;
        int size;
    };

    class GraphicsManager : public IModule
    {
    public:
        GraphicsManager(Engine &engine, WindowConfig config = {});
        ~GraphicsManager() override = default;

        void startup() override;
        void shutdown() override;
        void endFrame() override;

        void draw(const SpriteDrawCommand &command);
        void draw(const TextDrawCommand &command);

        void setTitle(std::string const &title);
        sf::RenderWindow &window() { return _window; }

    private:
        Engine &_engine;
        WindowConfig _config;
        sf::RenderWindow _window;
        std::vector<std::unique_ptr<DrawCommand>> _commandsQueue;
        sf::Sprite _sprite;
        sf::Font _font;
        sf::Text _text;
    };
}

#endif /* !GRAPHICSMANAGER_HPP_ */
