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
#include "EventBus.hpp"
#include "LevelStart.hpp"

namespace rengine {
    class Engine;
    class Registry
    {
    public:
        Registry(Engine &e, EventBus &eventBus) :
            _engine(e),
            _eventBus(eventBus),
            _currentLevel(0)
        {}
        template <class Component>
        SparseArray<Component> &registerComponent()
        {
            auto key = std::type_index(typeid(Component));
            _components_arrays[key] = SparseArray<Component>();
            _erase_functions[key] = [](Registry &r, entity_t const &e) {
                r.getComponents<Component>().erase(e);
            };
            return std::any_cast<SparseArray<Component> &>(_components_arrays[key]);
        }
        template <class Component>
        SparseArray<Component> &getComponents()
        {
            auto &slot = _components_arrays.at(std::type_index(typeid(Component)));
            return std::any_cast<SparseArray<Component> &>(slot);
        }
        template <class Component>
        SparseArray<Component> const &getComponents() const
        {
            const auto &slot = _components_arrays.at(std::type_index(typeid(Component)));
            return std::any_cast<SparseArray<Component> const &>(slot);
        }

        entity_t spawnEntity()
        {
            if (!_dead_entities.empty()) {
                std::size_t id = _dead_entities.back();
                _dead_entities.pop_back();
                return entity_t(id);
            }
            return entity_t(_next_entity++);
        }
        entity_t entityFromIndex(std::size_t idx) { return entity_t(idx); }
        void killEntity(entity_t const &e)
        {
            for (auto id : _dead_entities)
                if (id == e._id)
                    return;
            for (auto &[key, erase_fn] : _erase_functions) {
                erase_fn(*this, e);
            }
            _dead_entities.push_back(e);
        }

        template <typename Component>
        typename SparseArray<Component>::reference_type addComponent(entity_t const &to,
                                                                     Component &&c)
        {
            return getComponents<Component>().insertAt(to, std::forward<Component>(c));
        }
        template <typename Component, typename... Params>
        typename SparseArray<Component>::reference_type emplaceComponent(entity_t const &to,
                                                                         Params &&...p)
        {
            return getComponents<Component>().emplaceAt(to, std::forward<Params>(p)...);
        }
        template <typename Component>
        void removeComponent(entity_t const &from)
        {
            getComponents<Component>().erase(from);
        }

        void registerLevel(std::function<void(Engine &)> levelFunc)
        {
            _levels.push_back(levelFunc);
        }

        void registerEntityToLevel(entity_t &e) { _levelEntities.push_back(e._id); }

        void restartLevel()
        {
            clearLevel();
            startLevel();
        }

        void startLevel()
        {
            if (_currentLevel >= _levels.size())
                return;
            _eventBus.publish(LevelStart{});
            _levels[_currentLevel](_engine);
        }

        void increaseLevel()
        {
            clearLevel();
            if (_currentLevel + 1 < _levels.size())
                _currentLevel++;
        }

        void decreaseLevel()
        {
            clearLevel();
            if (_currentLevel - 1 > 0)
                _currentLevel--;
        }

        std::size_t getCurrentLevel() const { return _currentLevel; }

        void clearLevel()
        {
            while (_levelEntities.size() > 0) {
                killEntity(entityFromIndex(_levelEntities.back()));
                _levelEntities.pop_back();
            }
        }

    private:
        Engine &_engine;
        EventBus &_eventBus;
        std::unordered_map<std::type_index, std::any> _components_arrays;
        std::unordered_map<std::type_index, std::function<void(Registry &, entity_t const &)>>
            _erase_functions;
        std::vector<std::size_t> _dead_entities;
        std::size_t _next_entity = 0;
        std::vector<std::function<void(Engine &)>> _levels;
        std::size_t _currentLevel;
        std::vector<std::size_t> _levelEntities;
    };
}

#endif /* !REGISTRY_HPP_ */
