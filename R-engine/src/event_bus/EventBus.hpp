/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** EventBus
*/

#ifndef EVENTBUS_HPP_
    #define EVENTBUS_HPP_

    #include <vector>
    #include <functional>
    #include <typeindex>
    #include <unordered_map>
    #include <memory>
    #include <any>

namespace rengine {
    class EventBus {
        private:
            std::unordered_map<std::type_index, std::vector<std::function<void(const std::any&)>>> _subscribers;

        public:
            template <typename Event>
            void subscribe(std::function<void(const Event&)> callback) {
                _subscribers[typeid(Event)].push_back([callback](const std::any& e) {
                    callback(std::any_cast<const Event&>(e));
                });
            }

            template <typename Event>
            void publish(const Event& event) {
                auto it = _subscribers.find(typeid(Event));
                if (it != _subscribers.end()) {
                    for (const auto& callback : it->second) {
                        callback(event);
                    }
                }
            }
    };
}

#endif /* !EVENTBUS_HPP_ */
