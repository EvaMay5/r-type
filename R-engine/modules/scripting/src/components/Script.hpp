/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Script
*/

#ifndef SCRIPT_HPP_
#define SCRIPT_HPP_

#include <string>

namespace rengine {
    struct Script
    {
        std::string name;

        Script(std::string name) :
            name(std::move(name)){};
    };
}

#endif /* !SCRIPT_HPP_ */
