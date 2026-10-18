/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ISystem.hpp
*/

#ifndef ISYSTEM_HPP_
#define ISYSTEM_HPP_

namespace rengine
{
    class Engine;

    class ISystem
    {
    public:
        virtual ~ISystem() = default;
        virtual void operator()(Engine &e) = 0;
    };
}

#endif /* !ISYSTEM_HPP_ */
