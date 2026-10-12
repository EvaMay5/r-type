/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputManager
*/

#ifndef INPUT_MANAGER_HPP_
    #define INPUT_MANAGER_HPP_

#include <bitset>
#include <SFML/Window/Keyboard.hpp>

namespace rengine
{
    class Engine;

    class InputManager
    {
    public:
        using Key = sf::Keyboard::Key;

        explicit InputManager(Engine &engine) : _engine(engine) {}

        void startup();
        void shutdown();
        void update();

        bool isKeyDown(Key key) const;
        bool isKeyPressed(Key key) const;
        bool isKeyReleased(Key key) const;

    private:
        // la liste des keys avec leur status?
        void _set(Key key, bool value);

        Engine &_engine;
    };
}

#endif /* !INPUT_MANAGER_HPP_ */
