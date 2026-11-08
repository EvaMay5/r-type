/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ScriptManager
*/

#ifndef SCRIPTMANAGER_HPP_
#define SCRIPTMANAGER_HPP_

#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <sol/sol.hpp>
#include "Engine.hpp"
#include "IModule.hpp"

namespace rengine {
    class ScriptManager : public IModule
    {
    public:
        ScriptManager(Engine &engine, std::filesystem::path root = "assets/scripts");

        void shutdown() override;

        void setRoot(std::filesystem::path root) { _root = std::move(root); }
        std::filesystem::path const &getRoot() const { return _root; }
        std::filesystem::path resolve(std::filesystem::path const &path) const;

        bool loadScript(std::string const &name, std::filesystem::path const &path);
        bool hasScript(std::string const &name) const { return _scripts.contains(name); }
        sol::protected_function &getScript(std::string const &name);

        template <typename... Args>
        bool runScript(std::string const &name, Args &&...args)
        {
            auto it = _scripts.find(name);
            if (it == _scripts.end()) {
                std::cerr << "[ScriptManager] unknown script: " << name << std::endl;
                return false;
            }
            sol::protected_function_result result = it->second(std::forward<Args>(args)...);
            if (!result.valid()) {
                sol::error err = result;
                std::cerr << "[ScriptManager] " << name << ": " << err.what() << std::endl;
            }
            return result.valid();
        }

        sol::state &lua() { return _lua; }

        template <class C>
        void bindComponent(std::string const &name)
        {
            Registry &r = _engine.getRegistry();
            // reference_wrapper, not C &: sol pushes an optional's value by copy, which would
            // make every write from a script land on a temporary.
            _lua.set_function("Get" + name,
                              [&r](std::size_t e) -> sol::optional<std::reference_wrapper<C>> {
                                  auto &array = r.getComponents<C>();
                                  if (e < array.size() && array[e])
                                      return std::ref(*array[e]);
                                  return sol::nullopt;
                              });
            _lua.set_function(
                "Add" + name, [&r](std::size_t e, C const &component) -> std::reference_wrapper<C> {
                    return std::ref(*r.addComponent(r.entityFromIndex(e), C(component)));
                });
            _lua.set_function("Remove" + name,
                              [&r](std::size_t e) { r.removeComponent<C>(r.entityFromIndex(e)); });
        }

    private:
        Engine &_engine;
        std::filesystem::path _root;
        sol::state _lua;
        std::unordered_map<std::string, sol::protected_function> _scripts;

        void bindMath();
        void bindComponents();
        void bindEngine();
    };
}

#endif /* !SCRIPTMANAGER_HPP_ */
