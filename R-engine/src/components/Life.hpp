/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Life
*/

#ifndef LIFE_HPP_
#define LIFE_HPP_

namespace rengine {
    struct Life {
        int currentLife;
        int maxLife;

        Life() : Life(1) {};
        Life(int maxLife) : currentLife(maxLife), maxLife(maxLife) {};
    };
}

#endif /* !LIFE_HPP_ */
