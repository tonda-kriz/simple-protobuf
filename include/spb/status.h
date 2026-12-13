/*
 * Protobuf serialization library - error codes
 *
 * Copyright (c) 2026 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include <cstddef>

namespace spb
{
enum class status : unsigned char
{
    ok = 0,
    write_error,
    read_error,
    invalid_input_stream,
    invalid_base64,
    invalid_string_size,
    invalid_bytes_size,
    invalid_string_escape_sequence,
    invalid_enum_value,
    invalid_tag,
    invalid_wire_type,
    invalid_bool_value,
    invalid_int_value,
    invalid_utf8,
    int_overflow,
    max_size_exceeded,
    max_count_exceeded
};

struct codec_result
{
    // de/serialize status
    status code;

    // bytes read or written
    std::size_t bytes;

    constexpr explicit operator bool() const noexcept
    {
        return code == status::ok;
    }
};
} // namespace spb

#include "flags.h"

#if SPB_HAS_EXCEPTIONS
#include <stdexcept>

namespace spb
{
inline void throw_if_error(spb::status status)
{
    switch (status)
    {
    case spb::status::ok:
        [[likely]] return;

    case spb::status::write_error:
        throw std::runtime_error("write error");
    case spb::status::read_error:
        throw std::runtime_error("read error");

    case spb::status::invalid_input_stream:
        throw std::invalid_argument("invalid input stream");
    case spb::status::invalid_base64:
        throw std::invalid_argument("invalid base64");
    case spb::status::invalid_string_size:
        throw std::invalid_argument("invalid string size");
    case spb::status::invalid_string_escape_sequence:
        throw std::invalid_argument("invalid string escape sequence");
    case spb::status::invalid_bytes_size:
        throw std::invalid_argument("invalid bytes size");
    case spb::status::invalid_enum_value:
        throw std::invalid_argument("invalid enum value");
    case spb::status::invalid_tag:
        throw std::invalid_argument("invalid tag");
    case spb::status::invalid_wire_type:
        throw std::invalid_argument("invalid wire type");
    case spb::status::invalid_bool_value:
        throw std::invalid_argument("invalid bool value");
    case spb::status::invalid_int_value:
        throw std::invalid_argument("invalid int value");
    case spb::status::invalid_utf8:
        throw std::invalid_argument("invalid UTF-8");

    case spb::status::int_overflow:
        throw std::overflow_error("integer overflow");
    case spb::status::max_size_exceeded:
        throw std::length_error("maximum size exceeded");
    case spb::status::max_count_exceeded:
        throw std::length_error("maximum count exceeded");
    }

    throw std::invalid_argument("unknown status");
}
} // namespace spb
#endif
