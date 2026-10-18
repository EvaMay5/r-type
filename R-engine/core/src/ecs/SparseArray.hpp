/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** sparseArray
*/

#ifndef SPARSEARRAY_HPP_
#define SPARSEARRAY_HPP_

#include <vector>
#include <optional>
#include <memory>
#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace rengine {
    template <typename Component>
    class SparseArray
    {
    public:
        using value_type = std::optional<Component>;
        using reference_type = value_type &;
        using const_reference_type = value_type const &;
        using container_t = std::vector<value_type>;
        using size_type = typename container_t::size_type;
        using iterator = typename container_t::iterator;
        using const_iterator = typename container_t::const_iterator;

        SparseArray() = default;
        SparseArray(SparseArray const &) = default;
        SparseArray(SparseArray &&) noexcept = default;
        ~SparseArray() = default;

        SparseArray &operator=(SparseArray const &) = default;
        SparseArray &operator=(SparseArray &&) noexcept = default;

        reference_type operator[](size_t idx) { return _data[idx]; }
        const_reference_type operator[](size_t idx) const { return _data[idx]; }

        iterator begin() { return _data.begin(); }
        const_iterator begin() const { return _data.begin(); }
        const_iterator cbegin() const { return _data.cbegin(); }

        iterator end() { return _data.end(); }
        const_iterator end() const { return _data.end(); }
        const_iterator cend() const { return _data.cend(); }

        size_type size() const { return _data.size(); }

        reference_type insertAt(size_type pos, Component const &c)
        {
            _growTo(pos);
            _data[pos] = c;
            return _data[pos];
        }

        reference_type insertAt(size_type pos, Component &&c)
        {
            _growTo(pos);
            _data[pos] = std::move(c);
            return _data[pos];
        }

        template <class... Params>
        reference_type emplaceAt(size_type pos, Params &&...params)
        {
            _growTo(pos);
            auto alloc = _data.get_allocator();
            using traits = std::allocator_traits<decltype(alloc)>;
            value_type *slot = std::addressof(_data[pos]);

            traits::destroy(alloc, slot);
            traits::construct(alloc, slot, std::in_place, std::forward<Params>(params)...);
            return _data[pos];
        }

        void erase(size_type pos)
        {
            if (pos < _data.size())
            {
                _data[pos].reset();
            }
        }

        size_type getIndex(value_type const &v) const
        {
            auto it = std::find_if(
                _data.begin(),
                _data.end(),
                [&v](value_type const &e)
                { return std::addressof(e) == std::addressof(v); });
            if (it == _data.end())
            {
                throw std::out_of_range("SparseArray::get_index: not an element of this array");
            }
            return static_cast<size_type>(std::distance(_data.begin(), it));
        }

    private:
        container_t _data;

        void _growTo(size_type pos)
        {
            if (pos >= _data.size())
            {
                _data.resize(pos + 1);
            }
        }
    };
}

#endif /* !SPARSEARRAY_HPP_ */
