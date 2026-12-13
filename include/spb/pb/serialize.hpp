/*
 * Protobuf serialization library - protobuf deserialize library.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "../concepts.h"
#include "../status.h"
#include "../utf8.h"
#include "../validation.h"
#include "wire-types.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <spb/io/io.hpp>
#include <sys/types.h>
#include <type_traits>

namespace spb::pb::detail
{

struct ostream_verify
{
    spb::status status = spb::status::ok;

    void write(const void *, std::size_t) noexcept
    {
    }

    void write(uint8_t) noexcept
    {
    }

    void set_error(spb::status error) noexcept
    {
        status = (status == spb::status::ok) ? error : status;
    }
};

struct ostream_size
{
    static constexpr auto status = spb::status::ok;
    std::size_t size;

    void write(const void *, std::size_t data_size) noexcept
    {
        size += data_size;
    }

    void write(uint8_t) noexcept
    {
        ++size;
    }
};

struct ostream_buffer
{
    static constexpr auto status = spb::status::ok;
    uint8_t *p_buffer;

    explicit ostream_buffer(void *buffer) : p_buffer((uint8_t *)buffer)
    {
    }

    void write(uint8_t byte) noexcept
    {
        *p_buffer++ = byte;
    }

    void write(const void *data, std::size_t size) noexcept
    {
        memcpy(p_buffer, data, size);
        p_buffer += size;
    }
};

struct ostream_writer
{
    spb::io::writer on_write;
    std::size_t size   = 0;
    spb::status status = spb::status::ok;

    explicit ostream_writer(spb::io::writer writer) : on_write(writer)
    {
    }

    void write(uint8_t byte) noexcept
    {
        write(&byte, 1);
    }

    void write(const void *data, std::size_t data_size) noexcept
    {
        if (status != spb::status::ok) [[unlikely]]
            return;

        status = on_write(data, data_size) ? spb::status::ok : spb::status::write_error;
        size += data_size;
    }
};

template <typename T> constexpr bool verify_data() noexcept
{
    using stream_type = std::remove_cvref_t<T>;
    return std::is_same_v<stream_type, ostream_verify>;
}

template <serialize_mode = serialize_mode{}> std::size_t serialize_size(const auto &value) noexcept;
template <serialize_mode = serialize_mode{}>
std::size_t serialize_size(std::uint32_t field, const auto &value) noexcept;
template <serialize_mode> void serialize(auto &stream, const spb::detail::proto_message auto &value) noexcept;

inline std::size_t serialize_varint_size(std::uint64_t value) noexcept
{
    std::size_t size = 1;
    while (value >= 0x80)
    {
        ++size;
        value >>= 7;
    }
    return size;
}

void serialize_varint(auto &stream, std::uint64_t value) noexcept
{
    while (value >= 0x80)
    {
        stream.write((uint8_t)(value & 0x7F) | 0x80);
        value >>= 7;
    }
    stream.write((uint8_t)value);
}

void serialize_svarint(auto &stream, std::int64_t value) noexcept
{
    const auto tmp = std::uint64_t((value << 1) ^ (value >> 63));
    serialize_varint(stream, tmp);
}

void serialize_tag(auto &stream, std::uint32_t field_number, wire_type type) noexcept
{
    const auto tag = (field_number << 3) | std::uint32_t(type);
    serialize_varint(stream, tag);
}

template <serialize_mode>
void serialize(auto &, std::uint32_t, const spb::detail::proto_message auto &) noexcept;
template <serialize_mode>
void serialize(auto &, std::uint32_t, const spb::detail::proto_field_string auto &) noexcept;
template <serialize_mode>
void serialize(auto &, std::uint32_t, const spb::detail::proto_field_bytes auto &) noexcept;
template <serialize_mode>
void serialize(auto &, std::uint32_t, const spb::detail::proto_label_repeated auto &) noexcept;
template <serialize_mode>
void serialize(auto &, std::uint32_t, const spb::detail::proto_label_repeated_fixed_size auto &) noexcept;

template <serialize_mode> void serialize(auto &, std::uint32_t, const spb::detail::proto_map auto &) noexcept;

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field, spb::detail::proto_field_number auto value) noexcept
{
    serialize_tag(stream, field, to_wire_type(mode.encoder));
    serialize<mode>(stream, value);
}

template <serialize_mode mode>
void serialize(auto &stream, const spb::detail::proto_enum auto &value) noexcept
{
    using T = std::remove_cvref_t<decltype(value)>;

    const auto int_enum = (enum_type)value;
    if constexpr (verify_data<decltype(stream)>())
        check_enum_value<T>(stream, int_enum);

    serialize_varint(stream, int_enum);
}

template <serialize_mode mode>
void serialize(auto &stream, spb::detail::proto_field_int_or_float auto value) noexcept
{
    using T = std::remove_cvref_t<decltype(value)>;

    constexpr auto type = encoder_type(mode.encoder);
    if constexpr (type == scalar_encoder::varint)
    {
        static_assert(std::is_integral_v<T>);

        if constexpr (std::is_same_v<bool, T>)
        {
            const uint8_t tmp = value ? 1 : 0;
            return stream.write(tmp);
        }
        else if constexpr (std::is_signed_v<T>)
        {
            //- GPB is serializing all negative ints always as std::int64_t
            const auto u_value = std::uint64_t(std::int64_t(value));
            return serialize_varint(stream, u_value);
        }
        else
        {
            return serialize_varint(stream, value);
        }
    }
    else if constexpr (type == scalar_encoder::svarint)
    {
        static_assert(std::is_signed_v<T> && std::is_integral_v<T>);

        return serialize_svarint(stream, value);
    }
    else if constexpr (type == scalar_encoder::i32)
    {
        if constexpr (sizeof(value) == sizeof(std::uint32_t))
        {
            return stream.write(&value, sizeof(value));
        }
        else
        {
            const auto tmp = std::uint32_t(value);
            return stream.write(&tmp, sizeof(tmp));
        }
    }
    else if constexpr (type == scalar_encoder::i64)
    {
        if constexpr (sizeof(value) == sizeof(std::uint64_t))
        {
            return stream.write(&value, sizeof(value));
        }
        else
        {
            const auto tmp = std::uint64_t(value);
            return stream.write(&tmp, sizeof(tmp));
        }
    }
}

template <serialize_mode mode>
void serialize_packed(auto &stream,
                      const spb::detail::proto_label_repeated_fixed_size auto &container) noexcept
{
    static_assert(is_packed(mode.encoder), "repeated field with fixed size has to have attribute 'packed'");

    using ValueType = typename std::remove_cvref_t<decltype(container)>::value_type;

    for (std::size_t i = 0; i < container.size(); i++)
    {
        if constexpr (std::is_same_v<ValueType, bool>)
            serialize<mode>(stream, bool(container[i]));
        else
            serialize<mode>(stream, container[i]);
    }
}

template <serialize_mode mode>
void serialize(auto &stream, const spb::detail::proto_label_repeated_fixed_size auto &container) noexcept
{
    serialize_packed<mode>(stream, container);
}

template <serialize_mode mode>
void serialize_packed(auto &stream, const spb::detail::proto_label_repeated auto &container) noexcept
{
    static_assert(is_packed(mode.encoder), "repeated field has to have attribute 'packed'");

    using ValueType = typename std::remove_cvref_t<decltype(container)>::value_type;

    for (const auto &v : container)
    {
        if constexpr (std::is_same_v<ValueType, bool>)
            serialize<mode>(stream, bool(v));
        else
            serialize<mode>(stream, v);
    }
}

template <serialize_mode mode>
void serialize(auto &stream, const spb::detail::proto_label_repeated auto &container) noexcept
{
    serialize_packed<mode>(stream, container);
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field, const spb::detail::proto_field_string auto &value) noexcept
{
    if constexpr (verify_data<decltype(stream)>() && mode.max_size)
        (void)spb::detail::check_size(stream, value.size(), mode.max_size);

    if constexpr (verify_data<decltype(stream)>())
    {
        if (!spb::detail::utf8::validate(std::string_view(value.data(), value.size()))) [[unlikely]]
            stream.set_error(spb::status::invalid_utf8);
    }

    serialize_tag(stream, field, wire_type::length_delimited);
    serialize_varint(stream, value.size());
    stream.write(value.data(), value.size());
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field, const spb::detail::proto_field_bytes auto &value) noexcept
{
    if constexpr (verify_data<decltype(stream)>() && mode.max_size)
        (void)spb::detail::check_size(stream, value.size(), mode.max_size);

    serialize_tag(stream, field, wire_type::length_delimited);
    serialize_varint(stream, value.size());
    stream.write(value.data(), value.size());
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field, const spb::detail::proto_map auto &value) noexcept
{
    constexpr auto key_encoder   = serialize_mode{.encoder = mode.encoder};
    constexpr auto value_encoder = serialize_mode{.encoder = mode.encoder2};

    for (const auto &[k, v] : value)
    {
        serialize_tag(stream, field, wire_type::length_delimited);
        serialize_varint(stream, serialize_size<key_encoder>(1, k) + serialize_size<value_encoder>(2, v));
        serialize<key_encoder>(stream, 1, k);
        serialize<value_encoder>(stream, 2, v);
    }
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field,
               const spb::detail::proto_label_repeated auto &container) noexcept
{
    using value_type = typename std::remove_cvref_t<decltype(container)>::value_type;

    if constexpr (verify_data<decltype(stream)>() && mode.max_count)
        (void)spb::detail::check_count(stream, container.size(), mode.max_count);

    if constexpr (is_packed(mode.encoder))
    {
        if (container.empty())
            return;

        serialize_tag(stream, field, wire_type::length_delimited);
        serialize_varint(stream, serialize_size<mode>(container));
        serialize_packed<mode>(stream, container);
    }
    else
    {
        for (const auto &value : container)
        {
            if constexpr (std::is_same_v<value_type, bool>)
                serialize<mode>(stream, field, bool(value));
            else
                serialize<mode>(stream, field, value);
        }
    }
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field,
               const spb::detail::proto_label_repeated_fixed_size auto &container) noexcept
{
    static_assert(is_packed(mode.encoder), "repeated field with fixed size has to have attribute 'packed'");

    serialize_tag(stream, field, wire_type::length_delimited);
    serialize_varint(stream, serialize_size<mode>(container));
    serialize_packed<mode>(stream, container);
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field,
               const spb::detail::proto_label_optional auto &p_value) noexcept
{
    if (p_value.has_value())
        serialize<mode>(stream, field, *p_value);
}

template <serialize_mode mode, typename T>
void serialize(auto &stream, std::uint32_t field, const std::unique_ptr<T> &p_value) noexcept
{
    if (p_value)
        serialize<mode>(stream, field, *p_value);
}

template <serialize_mode mode>
void serialize(auto &stream, std::uint32_t field, const spb::detail::proto_message auto &value) noexcept
{
    serialize_tag(stream, field, wire_type::length_delimited);
    serialize_varint(stream, serialize_size<mode>(value));
    serialize_value(stream, value);
}

template <serialize_mode mode> auto serialize_size(const auto &value) noexcept -> std::size_t
{
    auto stream = ostream_size();
    serialize<mode>(stream, value);
    return stream.size;
}

template <serialize_mode mode> auto serialize_verify(const auto &value) noexcept -> spb::status
{
    auto stream = ostream_verify();
    serialize<mode>(stream, value);
    return stream.status;
}

template <serialize_mode mode>
auto serialize_size(std::uint32_t field, const auto &value) noexcept -> std::size_t
{
    auto stream = ostream_size();
    serialize<mode>(stream, field, value);
    return stream.size;
}

template <serialize_mode mode>
void serialize(auto &stream, const spb::detail::proto_message auto &value) noexcept
{
    serialize_value(stream, value);
}

} // namespace spb::pb::detail
