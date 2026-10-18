/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputManager
*/

#ifndef INPUT_MANAGER_HPP_
#define INPUT_MANAGER_HPP_

#include <bitset>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <SFML/Window.hpp>

namespace rengine
{
    class Engine;

    class InputManager
    {
    public:
        using Key = sf::Keyboard::Key;

        InputManager(Engine &engine);

        void startup();
        void shutdown();
        void update();

        bool isKeyDown(Key key) const;
        bool isKeyUp(Key key) const;

        // Action map: the arrow keys are bound to actions::Up/Down/Left/Right
        // by default. Several keys may set the same action.
        void bind(Key key, std::uint32_t action) { _bindings[key] |= action; }
        void unbind(Key key) { _bindings.erase(key); }
        // OR of the actions whose key is held down.
        std::uint32_t getActions() const;

    private:
        Engine &_engine;

        // Filled from the window's events, so only the focused window sees keys
        // (sf::Keyboard::isKeyPressed reads the keyboard globally).
        std::bitset<sf::Keyboard::KeyCount> _keys;
        std::unordered_map<Key, std::uint32_t> _bindings;

        void onClose(const sf::Event::Closed&);
        void onFocusLost(const sf::Event::FocusLost&);
        void onKeyPressed(const sf::Event::KeyPressed& keyPressed);
        void onKeyReleased(const sf::Event::KeyReleased& keyReleased);
    };
}

#endif /* !INPUT_MANAGER_HPP_ */
