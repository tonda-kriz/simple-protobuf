/*
 * Protobuf serialization library - std::expected emulation on C++20.
 *
 * Copyright (c) 2026 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */
#pragma once

#include "flags.h"

#if SPB_HAS_STD_EXPECTED
#include <expected>

namespace spb
{
template <class E> using unexpected = std::unexpected<E>;

template <typename T, typename E> using expected = std::expected<T, E>;
} // namespace spb

#else
#include <cassert>
#include <type_traits>
#include <utility>
#include <variant>

namespace spb
{
template <class E> struct unexpected
{
    E error;

    explicit unexpected(E e) : error(std::move(e))
    {
    }
};

template <class E> unexpected(E) -> unexpected<E>;

template <class T, class E> class expected
{
    static_assert(std::is_trivial_v<T> && std::is_standard_layout_v<T>);
    static_assert(std::is_trivial_v<E> && std::is_standard_layout_v<E>);

    std::variant<T, E> data;

  public:
    using value_type = T;
    using error_type = E;

    expected(T value) : data(std::in_place_index<0>, std::move(value))
    {
    }

    expected(unexpected<E> error) : data(std::in_place_index<1>, std::move(error.error))
    {
    }

    [[nodiscard]] bool has_value() const noexcept
    {
        return data.index() == 0;
    }

    explicit operator bool() const noexcept
    {
        return has_value();
    }

    T &value() &
    {
        return std::get<0>(data);
    }
    const T &value() const &
    {
        return std::get<0>(data);
    }
    T &&value() &&
    {
        return std::get<0>(std::move(data));
    }

    E &error() &
    {
        return std::get<1>(data);
    }
    const E &error() const &
    {
        return std::get<1>(data);
    }
    E &&error() &&
    {
        return std::get<1>(std::move(data));
    }

    T &operator*() &
    {
        return std::get<0>(data);
    }
    const T &operator*() const &
    {
        return std::get<0>(data);
    }

    T *operator->()
    {
        return &std::get<0>(data);
    }
    const T *operator->() const
    {
        return &std::get<0>(data);
    }
};

} // namespace spb
#endif

namespace spb
{
template <class E> auto make_unexpected(E &&error)
{
    using error_type = std::decay_t<E>;
    return unexpected<error_type>{std::forward<E>(error)};
}

} // namespace spb
