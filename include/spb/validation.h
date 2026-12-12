/*
 * Protobuf serialization library - utf8 support.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Reference: https://bjoern.hoehrmann.de/utf-8/decoder/dfa/
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "pb/wire-types.h"
#include "status.h"

namespace spb::detail
{
template <typename T> [[nodiscard]] bool check_enum_value(pb::detail::enum_type value) noexcept;

template <typename T> bool check_enum_value(auto &stream, pb::detail::enum_type value) noexcept
{
    if (check_enum_value<T>(value)) [[likely]]
        return true;

    stream.set_error(spb::status::invalid_enum_value);
    return false;
}

inline void check_if_value_fit_in_bits(auto &stream, auto value, uint32_t bits)
{
    if (detail::check_if_value_fit_in_bits(value, bits)) [[likely]]
        return;

    stream.set_error(spb::status::int_overflow);
}

[[nodiscard]] inline bool check_count(auto &stream, size_t size, size_t max_size) noexcept
{
    if (size <= max_size) [[likely]]
        return true;

    stream.set_error(spb::status::max_count_exceeded);
    return false;
}

[[nodiscard]] inline bool check_size(auto &stream, size_t size, size_t max_size) noexcept
{
    if (size <= max_size) [[likely]]
        return true;

    stream.set_error(spb::status::max_size_exceeded);
    return false;
}

inline void check_if_empty(auto &stream, const auto &sub_stream)
{
    if (!sub_stream.empty()) [[unlikely]]
        stream.set_error(spb::status::invalid_input_stream);
}
} // namespace spb::detail
