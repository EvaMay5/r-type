/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BoundedQueue
*/

#ifndef BOUNDEDQUEUE_HPP_
#define BOUNDEDQUEUE_HPP_

#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>

namespace rengine::net
{
    // Thread-safe FIFO with a maximum size: push() drops the value when the
    // queue is full, so a flood can never make memory grow without bound.
    template <class T>
    class BoundedQueue
    {
    public:
        explicit BoundedQueue(std::size_t capacity) : _capacity(capacity) {}

        bool push(T value)
        {
            std::lock_guard lock(_mutex);
            if (_items.size() >= _capacity) {
                ++_dropped;
                return false;
            }
            _items.push_back(std::move(value));
            return true;
        }

        std::optional<T> pop()
        {
            std::lock_guard lock(_mutex);
            if (_items.empty())
                return std::nullopt;
            T value = std::move(_items.front());
            _items.pop_front();
            return value;
        }

        void clear()
        {
            std::lock_guard lock(_mutex);
            _items.clear();
        }

        std::size_t dropped() const
        {
            std::lock_guard lock(_mutex);
            return _dropped;
        }

    private:
        mutable std::mutex _mutex;
        std::deque<T> _items;
        std::size_t _capacity;
        std::size_t _dropped = 0;
    };
}

#endif /* !BOUNDEDQUEUE_HPP_ */
