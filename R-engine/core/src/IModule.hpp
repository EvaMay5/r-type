/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** IModule
*/

#ifndef IMODULE_HPP_
#define IMODULE_HPP_

namespace rengine
{
    // An optional engine capability (network, window, input, audio...).
    // Added with Engine::addModule<T>(args...); the engine calls the hooks in
    // the order modules were added (shutdown in reverse order).
    //
    // A module receives the Engine in its constructor: that is where it
    // registers its components and systems, and gets the modules it depends
    // on with engine.getModule<T>() (they must have been added before).
    class IModule
    {
    public:
        virtual ~IModule() = default;

        // When run() starts / ends.
        virtual void startup() {}
        virtual void shutdown() {}
        // Once per loop turn, before the ticks due this turn (e.g. window events).
        virtual void beginFrame() {}
        // Every tick, before the update callback and the tick systems (e.g. receive packets).
        virtual void preTick() {}
        // Once per loop turn, after the frame systems (e.g. present the frame).
        virtual void endFrame() {}
    };
}

#endif /* !IMODULE_HPP_ */
