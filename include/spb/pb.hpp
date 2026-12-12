/*
 * Protobuf serialization library - Public API for protobuf.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "concepts.h"
#include "pb/deserialize.hpp"
#include "pb/serialize.hpp"
#include "spb/io/io.hpp"
#include "spb/pb/wire-types.h"
#include "spb/status.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <utility>

namespace spb::pb
{

struct serialize_options
{
    /**
     * @brief Writes the size of the message (as a varint) before the message itself.
     *        Compatible with Google's `writeDelimitedTo` and NanoPb's PB_ENCODE_DELIMITED.
     */
    bool delimited = false;
};

struct deserialize_options
{
    /**
     * @brief Expect the size of the message (encoded as a varint) to come before the message
     * itself. Compatible with Google's `parseDelimitedFrom` and NanoPb's PB_DECODE_DELIMITED. Will
     * return after having read the specified length; the spb::io::reader object can then be read
     * from again to get the next message (if any).
     */
    bool delimited = false;
};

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
[[nodiscard]] size_t serialize_size(const auto &message, const serialize_options & = {}) noexcept;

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
 * @param[out] result, serialized protobuf
 * @return serialized size in bytes
 * @example `auto serialized = std::vector<std::byte>();`
 *          `spb::pb::serialize(message, serialized);`
 */
template <spb::resizable_container Container>
[[nodiscard]] auto serialize(const auto &message, Container &result, const std::nothrow_t &,
                             const serialize_options & = {}) noexcept -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from buffer
 *
 * @return read bytes if status == status::ok
 */
[[nodiscard]] auto deserialize(auto &message, const void *buffer, std::size_t size, const std::nothrow_t &,
                               const deserialize_options & = {}) noexcept
    -> std::pair<spb::status, std::size_t>;

/**
 * @brief deserialize message from a reader
 *
 * @return read bytes if status == status::ok
 */
[[nodiscard]] auto deserialize(auto &message, spb::io::reader, const std::nothrow_t &,
                               const deserialize_options & = {}) noexcept
    -> std::pair<spb::status, std::size_t>;

#if SPB_HAS_EXCEPTIONS
/**
 * @brief serialize message via writer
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
 * @return serialized message
 * @throws std::exception on error
 * @example `auto serialized_message = spb::pb::serialize<std::vector<std::byte>>(message);`
 */
template <spb::resizable_container Container = std::string>
[[nodiscard]] Container serialize(const auto &message, const serialize_options & = {});

/**
 * @brief deserialize message from buffer
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, const void *buffer, std::size_t size,
                        const deserialize_options & = {});

/**
 * @brief deserialize message from a reader
 *
 * @return read bytes
 * @throws std::exception on error
 */
std::size_t deserialize(auto &message, spb::io::reader, const deserialize_options & = {});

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
std::size_t deserialize(Message &, const Container &, const deserialize_options & = {});

/**
 * @brief deserialize message from a container
 *
 * @return deserialized message
 * @throws std::exception on error
 * @example `auto serialized = std::vector<std::byte>( ... );`
 *          `auto message = spb::pb::deserialize<Message>(serialized);`
 */
template <typename Message, spb::size_container Container>
[[nodiscard]] Message deserialize(const Container &protobuf, const deserialize_options & = {});

/**
 * @brief deserialize message from a reader
 *
 * @return deserialized message
 * @throws std::exception on error
 */
template <typename Message>
[[nodiscard]] Message deserialize(spb::io::reader, const deserialize_options & = {});
#endif

[[nodiscard]] spb::status serialize_verify(const auto &message) noexcept
{
    auto stream = detail::ostream_verify();
    serialize_value(stream, message);
    return stream.status;
}

[[nodiscard]] size_t serialize_size(const auto &message, const serialize_options &options) noexcept
{
    const auto size = detail::serialize_size(message);
    return (options.delimited) ? size + detail::serialize_varint_size(size) : size;
}

[[nodiscard]] auto serialize(const auto &message, spb::io::writer on_write, const std::nothrow_t &,
                             const serialize_options &options) noexcept -> std::pair<spb::status, std::size_t>
{
    const auto status          = serialize_verify(message);
    const auto size            = detail::serialize_size(message);
    const auto serialized_size = options.delimited ? size + detail::serialize_varint_size(size) : size;

    if (status != spb::status::ok) [[unlikely]]
        return {status, serialized_size};

    auto stream = detail::ostream_writer{on_write};
    if (options.delimited)
        detail::serialize_varint(stream, size);

    serialize_value(stream, message);
    return {stream.status, serialized_size};
}

[[nodiscard]] auto serialize(const auto &message, void *buffer, const std::nothrow_t &,
                             const serialize_options &options) noexcept -> std::pair<spb::status, std::size_t>
{
    const auto status          = serialize_verify(message);
    const auto size            = detail::serialize_size(message);
    const auto serialized_size = options.delimited ? size + detail::serialize_varint_size(size) : size;

    if (status != spb::status::ok) [[unlikely]]
        return {status, serialized_size};

    auto stream = detail::ostream_buffer((uint8_t *)buffer);
    if (options.delimited)
        detail::serialize_varint(stream, size);

    serialize_value(stream, message);
    return {spb::status::ok, serialized_size};
}

template <spb::resizable_container Container>
[[nodiscard]] auto serialize(const auto &message, Container &result, const std::nothrow_t &,
                             const serialize_options &options) noexcept -> std::pair<spb::status, std::size_t>
{
    static_assert(sizeof(*result.data()) == sizeof(uint8_t));

    const auto status          = serialize_verify(message);
    const auto size            = detail::serialize_size(message);
    const auto serialized_size = options.delimited ? size + detail::serialize_varint_size(size) : size;

    if (status != spb::status::ok) [[unlikely]]
        return {status, serialized_size};

    result.resize(serialized_size);
    auto stream = detail::ostream_buffer((uint8_t *)result.data());
    if (options.delimited)
        detail::serialize_varint(stream, size);

    serialize_value(stream, message);
    return {spb::status::ok, result.size()};
}

[[nodiscard]] auto deserialize(auto &message, const void *buffer, size_t size, const std::nothrow_t &,
                               const deserialize_options &options) noexcept
    -> std::pair<spb::status, std::size_t>
{
    detail::istream_buffer stream((const uint8_t *)buffer, size);
    if (options.delimited)
    {
        const auto substream_length = read_varint<uint32_t>(stream);
        auto substream              = stream.sub_stream(substream_length);
        deserialize<detail::serialize_mode{}>(substream, message);
        stream.set_error(substream.status);
    }
    else
    {
        deserialize<detail::serialize_mode{}>(stream, message);
    }
    return {stream.status, size - stream.size()};
}

[[nodiscard]] auto deserialize(auto &message, spb::io::reader reader, const std::nothrow_t &,
                               const deserialize_options &options) noexcept
    -> std::pair<spb::status, std::size_t>
{
    detail::istream_reader stream{reader};
    if (options.delimited)
    {
        const auto substream_length = read_varint<uint32_t>(stream);
        auto substream              = stream.sub_stream(substream_length);
        deserialize<detail::serialize_mode{}>(substream, message);
        stream.set_error(substream.status);
    }
    else
    {
        deserialize<detail::serialize_mode{}>(stream, message);
    }
    return {stream.status, stream.consumed_size()};
}

#if SPB_HAS_EXCEPTIONS
std::size_t serialize(const auto &message, spb::io::writer on_write, const serialize_options &options)
{
    const auto [status, size] = serialize(message, on_write, std::nothrow, options);
    throw_if_error(status);
    return size;
}

size_t serialize(const auto &message, void *buffer, const serialize_options &options)
{
    const auto [status, size] = serialize(message, buffer, std::nothrow, options);
    throw_if_error(status);
    return size;
}

template <spb::resizable_container Container>
size_t serialize(const auto &message, Container &result, const serialize_options &options)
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

size_t deserialize(auto &message, const void *buffer, size_t size, const deserialize_options &options)
{
    const auto [status, result] = deserialize(message, buffer, size, std::nothrow, options);
    throw_if_error(status);
    return result;
}

size_t deserialize(auto &message, spb::io::reader reader, const deserialize_options &options)
{
    const auto [status, size] = deserialize(message, reader, std::nothrow, options);
    throw_if_error(status);
    return size;
}

template <typename Message, spb::size_container Container>
size_t deserialize(Message &message, const Container &protobuf, const deserialize_options &options)
{
    return deserialize(message, protobuf.data(), protobuf.size(), options);
}

template <typename Message, spb::size_container Container>
[[nodiscard]] Message deserialize(const Container &protobuf, const deserialize_options &options)
{
    auto message = Message{};
    deserialize(message, protobuf.data(), protobuf.size(), options);
    return message;
}

template <typename Message>
[[nodiscard]] Message deserialize(spb::io::reader reader, const deserialize_options &options)
{
    auto message = Message{};
    deserialize(message, reader, options);
    return message;
}
#endif
} // namespace spb::pb
