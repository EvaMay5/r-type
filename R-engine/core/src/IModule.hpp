/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** IModule
*/

#ifndef IMODULE_HPP_
#define IMODULE_HPP_

namespace rengine {
    class IModule
    {
    public:
        virtual ~IModule() = default;

        virtual void startup() {}
        virtual void shutdown() {}
        virtual void beginFrame() {}
        virtual void preTick() {}
        virtual void endFrame() {}
    };
}

#endif /* !IMODULE_HPP_ */
