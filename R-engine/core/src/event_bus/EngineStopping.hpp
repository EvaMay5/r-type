/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EngineStopping
*/

#ifndef ENGINESTOPPING_HPP_
#define ENGINESTOPPING_HPP_

namespace rengine {
    // Published once when run() leaves its loop, before the managers shut
    // down: the network is still open (e.g. to send a goodbye packet).
    struct EngineStopping
    {};
}

#endif /* !ENGINESTOPPING_HPP_ */
