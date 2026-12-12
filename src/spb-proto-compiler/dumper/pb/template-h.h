/*
 * Protobuf compiler - C++ code generator for Protobuf
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include <string_view>

constexpr std::string_view pb_includes_template =
    R"(#include "$"
#include <spb/pb/wire-types.h>
#include <spb/pb.hpp>
#include <spb/pb/deserialize.hpp>
#include <spb/pb/serialize.hpp>
#include <system_error>

)";

constexpr std::string_view pb_serialize_value_template =
    R"(void serialize_value(ostream_size &stream, const $ &message)
{
    return serialize_value_gen(stream, message);
}
void serialize_value(ostream_writer &stream, const $ &message)
{
    return serialize_value_gen(stream, message);
}
void serialize_value(ostream_buffer &stream, const $ &message)
{
    return serialize_value_gen(stream, message);
}
void serialize_value(ostream_verify &stream, const $ &message)
{
    return serialize_value_gen(stream, message);
}
void deserialize_value(istream_reader &stream, $ &message, tag_type tag)
{
    return deserialize_value_gen(stream, message, tag);
}
void deserialize_value(istream_buffer &stream, $ &message, tag_type tag)
{
    return deserialize_value_gen(stream, message, tag);
}
)";

constexpr std::string_view file_pb_header_enum_prototypes =
    R"(template <$> bool check_enum_value(enum_type) noexcept;
)";

constexpr std::string_view file_pb_header_prototypes =
    R"(void serialize_value(ostream_size &, const $ &);
void serialize_value(ostream_writer &, const $ &);
void serialize_value(ostream_buffer &, const $ &);
void serialize_value(ostream_verify &, const $ &);
void deserialize_value(istream_reader &, $ &, tag_type);
void deserialize_value(istream_buffer &, $ &, tag_type);
)";

constexpr std::string_view file_pb_header_template = R"(
/**
 * @brief verify message (called automatically in all serialize(...) functions)
 *
 * @return status
 */
[[nodiscard]] spb::status serialize_verify(const auto &message) noexcept;

/**
 * @brief return protobuf serialized size in bytes
 *
 * @return serialized size in bytes
 */
[[nodiscard]] size_t serialize_size(const auto &message, const serialize_options &) noexcept;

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
 * @param[out] result, serialized protobuf
 * @return serialized size in bytes
 * @example `auto serialized = std::vector<std::byte>();`
 *          `spb::pb::serialize(message, serialized);`
 */
template <spb::resizable_container Container>
[[nodiscard]] auto serialize(const auto &message, Container &result, const std::nothrow_t &,
                             const serialize_options &) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from buffer
 *
 * @return read bytes if status == status::ok
 */
[[nodiscard]] auto deserialize(auto &message, const void *buffer, std::size_t size, const std::nothrow_t &,
                               const deserialize_options &) noexcept
    -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from a reader
 *
 * @return read bytes if status == status::ok
 */
[[nodiscard]] auto deserialize(auto &message, spb::io::reader, const std::nothrow_t &,
                               const deserialize_options &) noexcept
    -> std::pair<spb::status, std::size_t>;

#if SPB_HAS_EXCEPTIONS
/**
 * @brief serialize message via writer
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
 * @return serialized message
 * @throws std::exception on error
 * @example `auto serialized_message = spb::pb::serialize<std::vector<std::byte>>(message);`
 */
template <spb::resizable_container Container>
[[nodiscard]] Container serialize(const auto &message, const serialize_options &);

/**
 * @brief deserialize message from buffer
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, const void *buffer, std::size_t size,
                        const deserialize_options &);

/**
 * @brief deserialize message from a reader
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, spb::io::reader, const deserialize_options &);

/**
 * @brief deserialize message from a container
 *
 * @return read bytes
 * @throws std::exception on error
 * @example `auto serialized = std::vector<std::byte>( ... );`
 *          `auto message = Message();`
 *          `spb::pb::deserialize(message, serialized);`
 */
template <typename Message, spb::size_container Container>
std::size_t deserialize(Message &, const Container &, const deserialize_options &);

/**
 * @brief deserialize message from a container
 *
 * @return deserialized message
 * @throws std::exception on error
 * @example `auto serialized = std::vector<std::byte>( ... );`
 *          `auto message = spb::pb::deserialize<Message>(serialized);`
 */
template <typename Message, spb::size_container Container>
[[nodiscard]] Message deserialize(const Container &protobuf, const deserialize_options &);

/**
 * @brief deserialize message from a reader
 *
 * @return deserialized message
 * @throws std::exception on error
 */
template <typename Message>
[[nodiscard]] Message deserialize(spb::io::reader, const deserialize_options &);
#endif
)";
