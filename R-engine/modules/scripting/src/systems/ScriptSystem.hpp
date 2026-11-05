/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ScriptSystem
*/

#ifndef SCRIPTSYSTEM_HPP_
#define SCRIPTSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Script.hpp"
#include "ScriptManager.hpp"

namespace rengine {
    class ScriptSystem : public ISystem
    {
    public:
        explicit ScriptSystem(ScriptManager &scripts) :
            _scripts(scripts)
        {}

        void operator()(Engine &e) override
        {
            auto &scripts = e.getRegistry().getComponents<Script>();

            for (std::size_t i = 0; i < scripts.size(); ++i) {
                if (!scripts[i])
                    continue;
                std::string const name = scripts[i]->name;
                _scripts.runScript(name, i);
            }
        }

    private:
        ScriptManager &_scripts;
    };
}

#endif /* !SCRIPTSYSTEM_HPP_ */
