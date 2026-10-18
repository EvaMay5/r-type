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
#include "IModule.hpp"

namespace rengine
{
    class Engine;

    // Input module: reads the window's events (requires the GraphicsManager
    // module), publishes OnKeyPressed / OnKeyReleased and answers "is this
    // key down?". Closing the window quits the engine. Registers Controllable
    // and the ControlSystem (local keyboard movement).
    class InputManager : public IModule
    {
    public:
        using Key = sf::Keyboard::Key;

        InputManager(Engine &engine);

        void beginFrame() override;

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
