/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Registry
*/

#ifndef REGISTRY_HPP_
#define REGISTRY_HPP_

#include <any>
#include <functional>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include <iostream>
#include "SparseArray.hpp"
#include "Entity.hpp"

namespace rengine {
    class Registry {
    public:
        Registry(Engine &e) : _engine(e), _currentLevel(0) {
            if (_levels.size() != 0)
                _levels[_currentLevel](_engine.get());
        };
        template <class Component>
        SparseArray<Component> &registerComponent() {
            auto key = std::type_index(typeid(Component));
            _components_arrays[key] = SparseArray<Component>();
            _erase_functions[key] = [](Registry &r, entity_t const &e) {
                r.getComponents<Component>().erase(e);
            };
            return std::any_cast<SparseArray<Component> &>(_components_arrays[key]);
        }
        template <class Component>
        SparseArray<Component> &getComponents() {
            auto &slot = _components_arrays.at(std::type_index(typeid(Component)));
            return std::any_cast<SparseArray<Component> &>(slot);
        }
        template <class Component>
        SparseArray<Component> const &getComponents() const {
            const auto &slot = _components_arrays.at(std::type_index(typeid(Component)));
            return std::any_cast<SparseArray<Component> const &>(slot);
        }

        entity_t spawnEntity() {
            if (!_dead_entities.empty()) {
                std::size_t id = _dead_entities.back();
                _dead_entities.pop_back();
                return entity_t(id);
            }
            return entity_t(_next_entity++);
        }
        entity_t entityFromIndex(std::size_t idx) {
            return entity_t(idx);
        }
        void killEntity(entity_t const &e) {
            for (auto id : _dead_entities)
                if (id == e._id)
                    return;
            for (auto &[key, erase_fn] : _erase_functions) {
                erase_fn(*this, e);
            }
            _dead_entities.push_back(e);
        }

        template <typename Component>
        typename SparseArray<Component>::reference_type addComponent(entity_t const &to, Component &&c) {
            return getComponents<Component>().insertAt(to, std::forward<Component>(c));
        }
        template <typename Component, typename... Params>
        typename SparseArray<Component>::reference_type emplaceComponent(entity_t const &to, Params &&...p) {
            return getComponents<Component>().emplaceAt(to, std::forward<Params>(p)...);
        }
        template <typename Component>
        void removeComponent(entity_t const &from) {
            getComponents<Component>().erase(from);
        }

        void registerLevel(std::function<void(Engine &)> levelFunc) {
            _levels.push_back(levelFunc);
        }

        void registerEntityToLevel(entity_t &e) {
            _levelEntities.push_back(e._id);
        }

        void restartLevel() {
            clearLevel();
            _levels[_currentLevel](_engine.get());
        }

        void incrementLevel() {
            clearLevel();
            if (_currentLevel + 1 < _levels.size())
                _currentLevel++;
            _levels[_currentLevel](_engine.get());
        }

        void decreaseLevel() {
            clearLevel();
            if (_currentLevel - 1> 0)
                _currentLevel--;
            _levels[_currentLevel](_engine.get());
        }

        std::size_t getCurrentLevel() const {
            return _currentLevel;
        }

    private:
        std::reference_wrapper<Engine> _engine;
        std::unordered_map<std::type_index, std::any> _components_arrays;
        std::unordered_map<std::type_index, std::function<void(Registry &, entity_t const &)>> _erase_functions;
        std::vector<std::size_t> _dead_entities;
        std::size_t _next_entity = 0;
        std::vector<std::function<void(Engine &)>> _levels;
        std::size_t _currentLevel;
        std::vector<std::size_t> _levelEntities;

        void clearLevel() {
            while (_levelEntities.size() > 0) {
                killEntity(entityFromIndex(_levelEntities.back()));
                _levelEntities.pop_back();
            }
        }
    };
}

#endif /* !REGISTRY_HPP_ */
