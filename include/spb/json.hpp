/*
 * Protobuf serialization library - Public API for JSON.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "spb/io/io.hpp"
#include "spb/json/field.hpp"
#include "spb/status.h"
#include "json/deserialize.hpp"
#include "json/field.hpp"
#include "json/options.h"
#include "json/serialize.hpp"
#include <cstdlib>
#include <getopt.h>
#include <new>
#include <utility>

namespace spb::json
{

/**
 * @brief return serialized size in bytes
 *
 * @return serialized size in bytes if status == status::ok
 */
[[nodiscard]] auto serialize_size(const auto &message, const std::nothrow_t &,
                                  const serialize_options & = {}) noexcept
    -> std::pair<spb::status, std::size_t>;

/**
 * @brief serialize message via writer
 *
 * @return serialized size in bytes if status == status::ok
 */
[[nodiscard]] auto serialize(const auto &message, spb::io::writer, const std::nothrow_t &,
                             const serialize_options & = {}) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief serialize message into buffer
 *
 * @return serialized size in bytes if status == status::ok
 */
[[nodiscard]] auto serialize(const auto &message, void *buffer, const std::nothrow_t &,
                             const serialize_options & = {}) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief serialize message into container
 *
 * @param[out] result, serialized JSON
 * @return serialized size in bytes if status == status::ok
 */
template <spb::resizable_container Container>
[[nodiscard]] auto serialize(const auto &message, Container &result, const std::nothrow_t &,
                             const serialize_options & = {}) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from buffer
 *
 * @return bytes read if status == status::ok
 */
[[nodiscard]] auto deserialize(auto &message, const void *buffer, std::size_t size,
                               const std::nothrow_t &) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from a reader
 *
 * @return bytes read if status == status::ok
 */
[[nodiscard]] auto deserialize(auto &message, spb::io::reader, const std::nothrow_t &) noexcept
    -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from a container
 *
 * @return bytes read if status == status::ok
 * @example `auto JSON = std::vector<std::byte>( ... );`
 *          `auto message = Message();`
 *          `if (spb::json::deserialize(message, JSON).first == spb::status::ok);`
 */
[[nodiscard]] auto deserialize(auto &message, const spb::size_container auto &,
                               const std::nothrow_t &) noexcept -> std::pair<spb::status, std::size_t>;

#if SPB_HAS_EXCEPTIONS
/**
 * @brief return serialized message size in bytes
 *
 * @throws std::exception on error
 */
[[nodiscard]] std::size_t serialize_size(const auto &message, const serialize_options & = {});

/**
 * @brief serialize message into writer
 *
 * @return serialized size in bytes
 * @throws std::exception on error
 */
std::size_t serialize(const auto &message, spb::io::writer, const serialize_options & = {});

/**
 * @brief serialize message into buffer
 *
 * @return serialized size in bytes
 * @throws std::exception on error
 */
std::size_t serialize(const auto &message, void *buffer, const serialize_options & = {});

/**
 * @brief serialize message into container
 *
 * @return serialized size in bytes
 * @throws std::exception on error
 */
template <spb::resizable_container Container>
std::size_t serialize(const auto &message, Container &result, const serialize_options & = {});

/**
 * @brief serialize message into container
 *
 * @return serialized JSON
 * @throws std::exception on error
 * @example `auto JSON = spb::json::serialize<std::string>(message);`
 */
template <spb::resizable_container Container = std::string>
[[nodiscard]] Container serialize(const auto &message, const serialize_options & = {});

/**
 * @brief deserialize message from a buffer
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, const void *buffer, size_t size);

/**
 * @brief deserialize message from a reader
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, spb::io::reader);

/**
 * @brief deserialize message from a container
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, const spb::size_container auto &json);

/**
 * @brief deserialize message from a container
 *
 * @throws std::exception on error
 * @example `auto JSON = std::string( ... );`
 *          `auto message = spb::json::deserialize<Message>(JSON);`
 */
template <typename Message> [[nodiscard]] Message deserialize(const spb::size_container auto &json);

/**
 * @brief deserialize message from a reader
 *
 * @throws std::exception on error
 */
template <typename Message> [[nodiscard]] Message deserialize(spb::io::reader reader);
#endif

[[nodiscard]] auto serialize_size(const auto &message, const std::nothrow_t &,
                                  const serialize_options &options) noexcept
    -> std::pair<spb::status, std::size_t>
{
    auto stream = detail::ostream_buffer{nullptr, options};
    detail::serialize<detail::field_attributes{}>(stream, message);
    return {stream.status, stream.end()};
}

[[nodiscard]] auto serialize(const auto &message, spb::io::writer on_write, const std::nothrow_t &,
                             const serialize_options &options) noexcept -> std::pair<spb::status, std::size_t>
{
    auto stream = detail::ostream_writer{on_write, options};
    detail::serialize<detail::field_attributes{}>(stream, message);
    return {stream.status, stream.end()};
}

[[nodiscard]] auto serialize(const auto &message, void *buffer, const std::nothrow_t &,
                             const serialize_options &options) noexcept -> std::pair<spb::status, std::size_t>
{
    auto stream = detail::ostream_buffer{(uint8_t *)buffer, options};
    detail::serialize<detail::field_attributes{}>(stream, message);
    return {stream.status, stream.end()};
}

template <spb::resizable_container Container>
[[nodiscard]] auto serialize(const auto &message, Container &result, const std::nothrow_t &,
                             const serialize_options &options) noexcept -> std::pair<spb::status, std::size_t>
{
    static_assert(sizeof(*result.data()) == sizeof(uint8_t));
    const auto [status, size] = serialize_size(message, std::nothrow, options);
    result.resize(size);
    return serialize(message, result.data(), std::nothrow, options);
}

[[nodiscard]] auto deserialize(auto &message, const void *buffer, size_t size,
                               const std::nothrow_t &) noexcept -> std::pair<spb::status, std::size_t>
{
    detail::istream_buffer stream((const uint8_t *)buffer, size);
    deserialize<detail::field_attributes{}>(stream, message);
    return {stream.status, size - stream.size()};
}

[[nodiscard]] auto deserialize(auto &message, spb::io::reader reader, const std::nothrow_t &) noexcept
    -> std::pair<spb::status, std::size_t>
{
    detail::istream_reader stream{reader};
    deserialize<detail::field_attributes{}>(stream, message);
    return {stream.status, stream.consumed_size()};
}

[[nodiscard]] auto deserialize(auto &message, const spb::size_container auto &json,
                               const std::nothrow_t &) noexcept -> std::pair<spb::status, std::size_t>
{
    return deserialize(message, json.data(), json.size(), std::nothrow);
}

#if SPB_HAS_EXCEPTIONS
[[nodiscard]] std::size_t serialize_size(const auto &message, const serialize_options &options)
{
    const auto [status, size] = serialize_size(message, std::nothrow, options);
    throw_if_error(status);
    return size;
}

std::size_t serialize(const auto &message, spb::io::writer on_write, const serialize_options &options)
{
    const auto [status, size] = serialize(message, on_write, std::nothrow, options);
    throw_if_error(status);
    return size;
}

std::size_t serialize(const auto &message, void *buffer, const serialize_options &options)
{
    const auto [status, size] = serialize(message, buffer, std::nothrow, options);
    throw_if_error(status);
    return size;
}

template <spb::resizable_container Container>
std::size_t serialize(const auto &message, Container &result, const serialize_options &options)
{
    const auto [status, size] = serialize(message, result, std::nothrow, options);
    throw_if_error(status);
    return size;
}

template <spb::resizable_container Container>
[[nodiscard]] Container serialize(const auto &message, const serialize_options &options)
{
    auto result = Container();
    serialize(message, result, options);
    return result;
}

std::size_t deserialize(auto &message, const void *buffer, std::size_t size)
{
    const auto [status, result] = deserialize(message, buffer, size, std::nothrow);
    throw_if_error(status);
    return result;
}

std::size_t deserialize(auto &message, spb::io::reader reader)
{
    const auto [status, size] = deserialize(message, reader, std::nothrow);
    throw_if_error(status);
    return size;
}

std::size_t deserialize(auto &message, const spb::size_container auto &json)
{
    return deserialize(message, json.data(), json.size());
}

template <typename Message> [[nodiscard]] Message deserialize(const spb::size_container auto &json)
{
    auto message = Message{};
    deserialize(message, json.data(), json.size());
    return message;
}

template <typename Message> [[nodiscard]] Message deserialize(spb::io::reader reader)
{
    auto message = Message{};
    deserialize(message, reader);
    return message;
}
#endif

} // namespace spb::json
