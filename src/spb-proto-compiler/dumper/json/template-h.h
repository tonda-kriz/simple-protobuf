/*
 * Protobuf compiler - C++ code generator for JSON
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include <string_view>

constexpr std::string_view json_includes_template =
    R"(#include "$"
#include <spb/json/serialize.hpp>
#include <spb/json/deserialize.hpp>
#include <system_error>

)";

constexpr std::string_view json_serialize_value_template =
    R"(void serialize_value(ostream_writer &stream, const $ &message)
{
    return serialize_value_gen(stream, message);
}
void serialize_value(ostream_buffer &stream, const $ &message)
{
    return serialize_value_gen(stream, message);
}
void deserialize_value(istream_reader &stream, $ &message)
{
    return deserialize_value_gen(stream, message);
}
void deserialize_value(istream_buffer &stream, $ &message)
{
    return deserialize_value_gen(stream, message);
}
)";

constexpr std::string_view file_json_header_prototypes =
    R"(void serialize_value(ostream_writer &, const $ &);
void serialize_value(ostream_buffer &, const $ &);
void deserialize_value(istream_reader &, $ &);
void deserialize_value(istream_buffer &, $ &);
)";

constexpr std::string_view file_json_header_template = R"(
/**
 * @brief return serialized size in bytes
 *
 * @return serialized size in bytes if status == status::ok
 */
[[nodiscard]] auto serialize_size(const auto &message, const std::nothrow_t &,
                                  const serialize_options &) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief serialize message via writer
 *
 * @return serialized size in bytes if status == status::ok
 */
[[nodiscard]] auto serialize(const auto &message, spb::io::writer, const std::nothrow_t &,
                             const serialize_options &) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief serialize message into buffer
 *
 * @return serialized size in bytes if status == status::ok
 */
[[nodiscard]] auto serialize(const auto &message, void *buffer, const std::nothrow_t &,
                             const serialize_options &) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief serialize message into container
 *
 * @param[out] result, serialized JSON
 * @return serialized size in bytes if status == status::ok
 */
template <spb::resizable_container Container>
[[nodiscard]] auto serialize(const auto &message, Container &result, const std::nothrow_t &,
                             const serialize_options &) noexcept -> std::pair<spb::status, std::size_t>;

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
[[nodiscard]] std::size_t serialize_size(const auto &message, const serialize_options &);

/**
 * @brief serialize message into writer
 *
 * @return serialized size in bytes
 * @throws std::exception on error
 */
std::size_t serialize(const auto &message, spb::io::writer, const serialize_options &);

/**
 * @brief serialize message into buffer
 *
 * @return serialized size in bytes
 * @throws std::exception on error
 */
std::size_t serialize(const auto &message, void *buffer, const serialize_options &);

/**
 * @brief serialize message into container
 *
 * @return serialized size in bytes
 * @throws std::exception on error
 */
template <spb::resizable_container Container>
std::size_t serialize(const auto &message, Container &result, const serialize_options &);

/**
 * @brief serialize message into container
 *
 * @return serialized JSON
 * @throws std::exception on error
 * @example `auto JSON = spb::json::serialize<std::string>(message);`
 */
template <spb::resizable_container Container>
[[nodiscard]] Container serialize(const auto &message, const serialize_options &);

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
)";
