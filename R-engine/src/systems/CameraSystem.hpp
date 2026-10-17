/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** CameraSystem
*/

#ifndef CAMERASYSTEM_HPP_
    #define CAMERASYSTEM_HPP_

#include "ISystem.hpp"
#include "Registry.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace rengine
{
    class CameraSystem : public ISystem
    {
    public:
        CameraSystem() = default;
        ~CameraSystem() = default;

        void operator()(Engine &e) override
        {
            e.getGraphicsManager().moveCamera({2.f, 0.f});
        }
    };
}

#endif /* !CAMERASYSTEM_HPP_ */
