/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputManager
*/

#ifndef INPUT_MANAGER_HPP_
#define INPUT_MANAGER_HPP_

#include <bitset>
#include <functional>
#include <SFML/Window.hpp>

namespace rengine
{
    class Engine;

    class InputManager
    {
    public:
        using Key = sf::Keyboard::Key;

        InputManager(Engine &engine) : _engine(engine) {}

        void startup();
        void shutdown();
        void update();

        bool isKeyDown(Key key) const;
        bool isKeyUp(Key key) const;

    private:
        Engine &_engine;

        // Filled from the window's events, so only the focused window sees keys
        // (sf::Keyboard::isKeyPressed reads the keyboard globally).
        std::bitset<sf::Keyboard::KeyCount> _keys;

        void onClose(const sf::Event::Closed&);
        void onFocusLost(const sf::Event::FocusLost&);
        void onKeyPressed(const sf::Event::KeyPressed& keyPressed);
        void onKeyReleased(const sf::Event::KeyReleased& keyReleased);
    };
}

#endif /* !INPUT_MANAGER_HPP_ */
