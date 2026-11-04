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

namespace rengine {
    class Engine;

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
        std::bitset<sf::Keyboard::KeyCount> _keys;

        void onClose(const sf::Event::Closed &);
        void onFocusLost(const sf::Event::FocusLost &);
        void onKeyPressed(const sf::Event::KeyPressed &keyPressed);
        void onKeyReleased(const sf::Event::KeyReleased &keyReleased);
    };
}

#endif /* !INPUT_MANAGER_HPP_ */
