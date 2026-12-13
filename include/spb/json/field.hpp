/*
 * Protobuf serialization library - JSON field attributes.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include <cstddef>

namespace spb::json::detail
{
struct field_attributes
{
    size_t max_count = 0;
    size_t max_size  = 0;
};

} // namespace spb::json::detail
