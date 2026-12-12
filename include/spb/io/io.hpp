/*
 * Protobuf serialization library - generic reader and writer.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once
#include "function_ref.hpp"
#include <cstddef>
#include <cstdlib>
#include <limits>

namespace spb::io
{
/**
 * @brief generic writer used to write exactly `size` number of bytes from `p_data`
 *
 * @param[in] p_data input buffer
 * @param[in] size input buffer size
 * @return status
 */
using writer = spb::detail::function_ref<bool(const void *p_data, size_t size)>;

constexpr auto ReadError = std::numeric_limits<std::size_t>::max();

/**
 * @brief generic reader used to read up to `size` number of bytes into `p_data`
 *
 * @param p_data output buffer (this is never nullptr)
 * @param[in] size number of bytes to read (this is always > 0)
 * @return number of bytes copied into `p_data`, could be less than `size`.
 *         0 indicates end-of-file.
 *         ReadError indicates read error.
 *
 */
using reader = spb::detail::function_ref<std::size_t(void *p_data, size_t size)>;

} // namespace spb::io
