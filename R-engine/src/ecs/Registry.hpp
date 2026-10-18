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
#include <set>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include "SparseArray.hpp"
#include "Entity.hpp"

namespace rengine {
    class Registry {
    public:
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
            std::size_t id = _next_entity;
            if (!_dead_entities.empty()) {
                id = _dead_entities.back();
                _dead_entities.pop_back();
            } else {
                ++_next_entity;
                _alive.resize(_next_entity, false);
            }
            _alive[id] = true;
            return entity_t(id);
        }
        entity_t entityFromIndex(std::size_t idx) {
            return entity_t(idx);
        }
        bool isAlive(std::size_t idx) const {
            return idx < _alive.size() && _alive[idx];
        }
        // Removes the entity right away. Killing a dead entity does nothing, so
        // its id can never be handed out twice by spawnEntity().
        void killEntity(entity_t const &e) {
            if (!isAlive(e))
                return;
            for (auto &[key, erase_fn] : _erase_functions) {
                erase_fn(*this, e);
            }
            _alive[e] = false;
            _pendingDestroy.erase(e);
            _dead_entities.push_back(e);
        }
        // Safe to call from systems and event handlers: the entity is killed
        // by the engine at the end of the tick (see Engine), after an
        // EntityDestroyed event. Calling it several times is fine.
        void markForDestroy(entity_t const &e) {
            if (isAlive(e))
                _pendingDestroy.insert(e);
        }
        bool isMarkedForDestroy(std::size_t idx) const {
            return _pendingDestroy.contains(idx);
        }
        std::vector<entity_t> takePendingDestroy() {
            std::vector<entity_t> out;
            out.reserve(_pendingDestroy.size());
            for (std::size_t id : _pendingDestroy)
                out.push_back(entity_t(id));
            _pendingDestroy.clear();
            return out;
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

    private:
        std::unordered_map<std::type_index, std::any> _components_arrays;
        std::unordered_map<std::type_index, std::function<void(Registry &, entity_t const &)>> _erase_functions;
        std::vector<std::size_t> _dead_entities;
        std::vector<bool> _alive;
        std::set<std::size_t> _pendingDestroy;
        std::size_t _next_entity = 0;
    };
}

#endif /* !REGISTRY_HPP_ */
