/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Life
*/

#ifndef LIFE_HPP_
#define LIFE_HPP_

namespace rengine {
    struct Life
    {
        int currentLife;
        int maxLife;

        Life(int maxLife) :
            maxLife(maxLife),
            currentLife(maxLife)
        {}
    };
}

#endif /* !LIFE_HPP_ */
