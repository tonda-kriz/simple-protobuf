/*
 * Protobuf serialization library - validation.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Reference: https://bjoern.hoehrmann.de/utf-8/decoder/dfa/
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "../status.h"
#include "wire-types.h"

namespace spb::pb::detail
{
template <typename T> [[nodiscard]] bool check_enum_value(enum_type value) noexcept;

template <typename T> bool check_enum_value(auto &stream, enum_type value) noexcept
{
    if (check_enum_value<T>(value)) [[likely]]
        return true;

    stream.set_error(spb::status::invalid_enum_value);
    return false;
}

inline void check_tag(auto &stream, tag_type tag)
{
    if (field_from_tag(tag) == 0) [[unlikely]]
        stream.set_error(spb::status::invalid_tag);
}

inline void check_wire_type(auto &stream, wire_type type1, wire_type type2)
{
    if (type1 == type2) [[likely]]
        return;

    stream.set_error(spb::status::invalid_wire_type);
}
} // namespace spb::pb::detail
