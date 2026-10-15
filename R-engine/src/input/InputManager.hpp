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
        using KeyPressedCallback = std::function<void(const sf::Event::KeyPressed &)>;
        using KeyReleasedCallback = std::function<void(const sf::Event::KeyReleased &)>;

        InputManager(Engine &engine) : _engine(engine) {}

        void startup();
        void shutdown();
        void update();

        void addKeyPressedCallback(KeyPressedCallback f);
        void addKeyReleasedCallback(KeyReleasedCallback f);

        bool isKeyDown(Key key) const;
        bool isKeyUp(Key key) const;

    private:
        Engine &_engine;
        std::vector<KeyPressedCallback> _keyPressedCallbacks;
        std::vector<KeyReleasedCallback> _keyReleasedCallbacks;

        void onClose(const sf::Event::Closed&);
        void onKeyPressed(const sf::Event::KeyPressed& keyPressed);
        void onKeyReleased(const sf::Event::KeyReleased& keyReleased);
    };
}

#endif /* !INPUT_MANAGER_HPP_ */
