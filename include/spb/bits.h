/*
 * Protobuf serialization library - bit-fields support.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include <cassert>
#include <climits>
#include <cstdint>
#include <type_traits>

namespace spb::detail
{
template <typename T>
concept signed_int = std::is_signed_v<T> && std::is_integral_v<T>;

template <typename T>
concept unsigned_int = !std::is_signed_v<T> && std::is_integral_v<T>;

[[nodiscard]] inline bool check_if_value_fit_in_bits(signed_int auto value, uint32_t bits)
{
    assert(sizeof(value) * CHAR_BIT >= bits);
    assert(bits > 0);

    decltype(value) max = (1LL << (bits - 1)) - 1;
    decltype(value) min = -(1LL << (bits - 1));

    return ((value >= min) & (value <= max));
}

[[nodiscard]] inline bool check_if_value_fit_in_bits(unsigned_int auto value, uint32_t bits)
{
    assert(sizeof(value) * CHAR_BIT >= bits);

    decltype(value) max = (1LL << bits) - 1;

    return (value <= max);
}

} // namespace spb::detail
