/*
 * Protobuf serialization library - protobuf deserialize library.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "../bits.h"
#include "../concepts.h"
#include "../status.h"
#include "../utf8.h"
#include "../validation.h"
#include "validation.h"
#include "wire-types.h"
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <spb/io/io.hpp>
#include <stdexcept>
#include <string_view>
#include <type_traits>

namespace spb::pb::detail
{

struct istream_reader
{
    std::size_t bytes_left;
    std::size_t consumed_bytes = 0;
    spb::io::reader on_read;
    spb::status status = spb::status::ok;

    istream_reader(spb::io::reader reader,
                   std::size_t size = std::numeric_limits<std::size_t>::max()) noexcept
        : bytes_left(size), on_read(reader)
    {
    }
    std::size_t consumed_size() const noexcept
    {
        return consumed_bytes;
    }
    std::size_t size() const noexcept
    {
        return status == spb::status::ok ? bytes_left : 0;
    }
    bool empty() const noexcept
    {
        return size() == 0;
    }
    void set_error(spb::status error) noexcept
    {
        status = (status == spb::status::ok) ? error : status;
    }
    [[nodiscard]] std::size_t read(void *data, std::size_t data_size)
    {
        data_size = std::min(data_size, size());
        if (data_size == 0) [[unlikely]]
            return 0;

        const auto size = on_read(data, data_size);
        if (size == io::ReadError) [[unlikely]]
        {
            set_error(spb::status::read_error);
            return 0;
        }

        bytes_left -= size;
        consumed_bytes += size;
        return size;
    }

    template <typename T> [[nodiscard]] T read_byte_or(T value)
    {
        uint8_t result;
        return read(&result, sizeof(result)) == sizeof(result) ? result : value;
    }

    bool read_exact(void *data, std::size_t data_size)
    {
        while (data_size > 0)
        {
            auto chunk_size = read(data, data_size);
            if (chunk_size == 0) [[unlikely]]
            {
                set_error(spb::status::invalid_input_stream);
                return false;
            }

            data_size -= chunk_size;
        }
        return true;
    }

    [[nodiscard]] istream_reader sub_stream(std::size_t sub_size)
    {
        if (size() < sub_size) [[unlikely]]
        {
            set_error(spb::status::invalid_input_stream);
            return istream_reader(on_read, 0);
        }

        bytes_left -= sub_size;
        consumed_bytes += sub_size;
        return istream_reader(on_read, sub_size);
    }

    void skip(std::size_t size)
    {
        uint8_t buffer[128];
        while (size > 0)
        {
            const auto chunk_size = std::min(size, sizeof(buffer));
            if (!read_exact(buffer, chunk_size)) [[unlikely]]
                return;

            size -= chunk_size;
        }
    }
};

struct istream_buffer
{
    const uint8_t *p_start;
    const uint8_t *p_end;
    spb::status status = spb::status::ok;

    istream_buffer(const uint8_t *start, const uint8_t *end) noexcept : p_start(start), p_end(end)
    {
        assert(start <= end);
    }
    istream_buffer(const uint8_t *start, std::size_t size) noexcept : p_start(start), p_end(start + size)
    {
    }
    std::size_t size() const noexcept
    {
        assert(p_start <= p_end);
        return (status == spb::status::ok) ? p_end - p_start : 0;
    }
    bool empty() const noexcept
    {
        return size() == 0;
    }
    void set_error(spb::status error) noexcept
    {
        status = (status == spb::status::ok) ? error : status;
    }

    [[nodiscard]] std::size_t read(void *data, std::size_t data_size) noexcept
    {
        data_size = std::min(data_size, size());
        memcpy(data, p_start, data_size);
        p_start += data_size;
        return data_size;
    }

    template <typename T> [[nodiscard]] T read_byte_or(T value) noexcept
    {
        if (size() > 0) [[likely]]
            return *p_start++;

        return value;
    }

    bool read_exact(void *data, std::size_t data_size)
    {
        if (read(data, data_size) == data_size) [[likely]]
            return true;

        set_error(spb::status::invalid_input_stream);
        return false;
    }

    [[nodiscard]] istream_buffer sub_stream(std::size_t sub_size)
    {
        if (size() < sub_size) [[unlikely]]
        {
            set_error(spb::status::invalid_input_stream);
            return istream_buffer(nullptr, nullptr);
        }

        const auto sub_start = p_start;
        p_start += sub_size;
        return istream_buffer(sub_start, sub_size);
    }

    void skip(std::size_t size)
    {
        if (this->size() < size) [[unlikely]]
        {
            set_error(spb::status::invalid_input_stream);
            return;
        }

        p_start += size;
    }
};

void skip(auto &stream, wire_type);

template <serialize_mode, std::size_t ordinal, typename T>
void deserialize_variant(auto &stream, T &variant, wire_type type);

template <serialize_mode, typename T>
auto deserialize_bitfield(auto &stream, std::uint32_t bits, wire_type type) -> T;

uint8_t read_byte_or_error(auto &stream)
{
    const auto result = stream.read_byte_or(-1);
    if (result >= 0) [[likely]]
        return (uint8_t)result;

    stream.set_error(spb::status::invalid_input_stream);
    return 0;
}

[[nodiscard]] auto read_tag_or_eof(auto &stream) -> tag_type
{
    const auto byte_or_eof = stream.read_byte_or(-1);
    if (byte_or_eof < 0) [[unlikely]]
        return tag_type::eof;

    auto byte = (uint8_t)(byte_or_eof);
    auto tag  = (std::uint32_t)(byte & 0x7F);

    for (std::size_t shift = CHAR_BIT - 1; (byte & 0x80) != 0; shift += CHAR_BIT - 1)
    {
        if (shift >= sizeof(tag) * CHAR_BIT) [[unlikely]]
            stream.set_error(spb::status::invalid_tag);

        byte = read_byte_or_error(stream);
        tag |= std::uint64_t(byte & 0x7F) << shift;
    }

    const auto result = tag_type(tag);
    check_tag(stream, result);
    return result;
}

template <typename T> [[nodiscard]] auto read_varint(auto &stream) -> T
{
    if constexpr (std::is_same_v<T, bool>)
    {
        switch (stream.read_byte_or(-1))
        {
        case 0:
            return false;
        case 1:
            return true;
        default:
            [[unlikely]] stream.set_error(spb::status::invalid_bool_value);
            return false;
        }
    }
    else
    {
        auto value = std::uint64_t(0);

        for (auto shift = 0U; shift < sizeof(value) * CHAR_BIT; shift += CHAR_BIT - 1)
        {
            uint8_t byte = read_byte_or_error(stream);
            value |= std::uint64_t(byte & 0x7F) << shift;
            if ((byte & 0x80) == 0)
            {
                if constexpr (std::is_signed_v<T> && sizeof(T) < sizeof(value))
                {
                    //- GPB encodes signed varints always as 64-bits
                    //- so int32_t(-2) is encoded as "\xfe\xff\xff\xff\xff\xff\xff\xff\xff\x01",
                    // same as int64_t(-2)
                    //- but it should be encoded as  "\xfe\xff\xff\xff\x0f"
                    value = T(value);
                }
                auto result = T(value);
                if constexpr (std::is_signed_v<T>)
                {
                    if (result == std::make_signed_t<T>(value)) [[likely]]
                        return result;
                }
                else
                {
                    if (result == value) [[likely]]
                        return result;
                }

                break;
            }
        }
        stream.set_error(spb::status::invalid_int_value);
        return 0;
    }
}

template <serialize_mode>
void deserialize(auto &stream, spb::detail::proto_message auto &value, wire_type type);
template <serialize_mode>
void deserialize(auto &stream, spb::detail::proto_field_int_or_float auto &value, wire_type type);
template <serialize_mode>
void deserialize(auto &stream, spb::detail::proto_field_bytes auto &value, wire_type type);
template <serialize_mode>
void deserialize(auto &stream, spb::detail::proto_field_string auto &value, wire_type type);
template <serialize_mode, spb::detail::proto_label_repeated Container>
void deserialize(auto &stream, Container &value, wire_type type);
template <serialize_mode, spb::detail::proto_label_repeated_fixed_size Container>
void deserialize(auto &stream, Container &value, wire_type type);
template <serialize_mode, spb::detail::proto_label_optional Container>
void deserialize(auto &stream, Container &p_value, wire_type type);

template <serialize_mode> void deserialize(auto &stream, spb::detail::proto_map auto &value, wire_type type);

template <serialize_mode, typename T>
void deserialize(auto &stream, std::unique_ptr<T> &value, wire_type type);

template <typename T, typename signedT, typename unsignedT> auto create_tmp_var()
{
    if constexpr (std::is_signed<T>::value)
    {
        return signedT();
    }
    else
    {
        return unsignedT();
    }
}

template <serialize_mode mode, typename T>
auto deserialize_bitfield(auto &stream, std::uint32_t bits, wire_type type) -> T
{
    auto value = T();
    if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::svarint)
    {
        check_wire_type(stream, type, wire_type::varint);
        auto tmp = read_varint<std::make_unsigned_t<T>>(stream);
        value    = T((tmp >> 1) ^ (~(tmp & 1) + 1));
    }
    else if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::varint)
    {
        check_wire_type(stream, type, wire_type::varint);
        value = read_varint<T>(stream);
    }
    else if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::i32)
    {
        static_assert(sizeof(T) <= sizeof(std::uint32_t));

        check_wire_type(stream, type, wire_type::fixed32);

        if constexpr (sizeof(value) == sizeof(std::uint32_t))
        {
            stream.read_exact(&value, sizeof(value));
        }
        else
        {
            auto tmp = create_tmp_var<T, int32_t, std::uint32_t>();
            stream.read_exact(&tmp, sizeof(tmp));
            spb::detail::check_if_value_fit_in_bits(stream, tmp, bits);
            value = T(tmp);
        }
    }
    else if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::i64)
    {
        static_assert(sizeof(T) <= sizeof(std::uint64_t));
        check_wire_type(stream, type, wire_type::fixed64);

        if constexpr (sizeof(value) == sizeof(std::uint64_t))
        {
            stream.read_exact(&value, sizeof(value));
        }
        else
        {
            auto tmp = create_tmp_var<T, int64_t, std::uint64_t>();
            stream.read_exact(&tmp, sizeof(tmp));
            spb::detail::check_if_value_fit_in_bits(stream, tmp, bits);
            value = T(tmp);
        }
    }
    spb::detail::check_if_value_fit_in_bits(stream, value, bits);
    return value;
}

template <serialize_mode mode>
void deserialize(auto &stream, spb::detail::proto_enum auto &value, wire_type type)
{
    using T = std::remove_cvref_t<decltype(value)>;

    if constexpr (!is_packed(mode.encoder))
    {
        check_wire_type(stream, type, wire_type::varint);
    }
    const auto int_enum = read_varint<enum_type>(stream);
    check_enum_value<T>(stream, int_enum);
    value = (T)int_enum;
}

template <serialize_mode mode>
void deserialize(auto &stream, spb::detail::proto_field_int_or_float auto &value, wire_type type)
{
    using T = std::remove_cvref_t<decltype(value)>;

    if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::svarint)
    {
        if constexpr (!is_packed(mode.encoder))
        {
            check_wire_type(stream, type, wire_type::varint);
        }
        auto tmp = read_varint<std::make_unsigned_t<T>>(stream);
        value    = T((tmp >> 1) ^ (~(tmp & 1) + 1));
    }
    else if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::varint)
    {
        if constexpr (!is_packed(mode.encoder))
        {
            check_wire_type(stream, type, wire_type::varint);
        }
        value = read_varint<T>(stream);
    }
    else if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::i32)
    {
        static_assert(sizeof(T) <= sizeof(std::uint32_t));

        if constexpr (!is_packed(mode.encoder))
        {
            check_wire_type(stream, type, wire_type::fixed32);
        }
        if constexpr (sizeof(value) == sizeof(std::uint32_t))
        {
            stream.read_exact(&value, sizeof(value));
        }
        else
        {
            if constexpr (std::is_signed_v<T>)
            {
                auto tmp = int32_t(0);
                stream.read_exact(&tmp, sizeof(tmp));
                if (tmp > std::numeric_limits<T>::max() || tmp < std::numeric_limits<T>::min()) [[unlikely]]
                    stream.set_error(spb::status::int_overflow);

                value = T(tmp);
            }
            else
            {
                auto tmp = std::uint32_t(0);
                stream.read_exact(&tmp, sizeof(tmp));
                if (tmp > std::numeric_limits<T>::max()) [[unlikely]]
                    stream.set_error(spb::status::int_overflow);

                value = T(tmp);
            }
        }
    }
    else if constexpr (scalar_encoder(mode.encoder) == scalar_encoder::i64)
    {
        static_assert(sizeof(T) <= sizeof(std::uint64_t));
        if constexpr (!is_packed(mode.encoder))
        {
            check_wire_type(stream, type, wire_type::fixed64);
        }
        if constexpr (sizeof(value) == sizeof(std::uint64_t))
        {
            stream.read_exact(&value, sizeof(value));
        }
        else
        {
            if constexpr (std::is_signed_v<T>)
            {
                auto tmp = int64_t(0);
                stream.read_exact(&tmp, sizeof(tmp));
                if (tmp > std::numeric_limits<T>::max() || tmp < std::numeric_limits<T>::min()) [[unlikely]]
                    stream.set_error(spb::status::int_overflow);

                value = T(tmp);
            }
            else
            {
                auto tmp = std::uint64_t(0);
                stream.read_exact(&tmp, sizeof(tmp));
                if (tmp > std::numeric_limits<T>::max()) [[unlikely]]
                    stream.set_error(spb::status::int_overflow);

                value = T(tmp);
            }
        }
    }
}

template <serialize_mode mode, spb::detail::proto_label_optional Container>
void deserialize(auto &stream, Container &p_value, wire_type type)
{
    auto &value = p_value.emplace(typename Container::value_type());
    deserialize<mode>(stream, value, type);
}

template <serialize_mode mode>
void deserialize(auto &stream, spb::detail::proto_field_string auto &value, wire_type type)
{
    check_wire_type(stream, type, wire_type::length_delimited);
    if constexpr (mode.max_size)
    {
        if (!spb::detail::check_size(stream, stream.size(), mode.max_size)) [[unlikely]]
            return;
    }

    if constexpr (spb::detail::proto_field_string_resizable<decltype(value)>)
    {
        value.resize(stream.size());
    }
    else
    {
        if (value.size() != stream.size()) [[unlikely]]
        {
            stream.set_error(spb::status::invalid_string_size);
            return;
        }
    }
    stream.read_exact(value.data(), stream.size());
    if (!spb::detail::utf8::validate(std::string_view(value.data(), value.size()))) [[unlikely]]
        stream.set_error(spb::status::invalid_utf8);
}

template <serialize_mode mode, typename T>
void deserialize(auto &stream, std::unique_ptr<T> &value, wire_type type)
{
    value = std::make_unique<T>();
    deserialize<mode>(stream, *value, type);
}

template <serialize_mode mode>
void deserialize(auto &stream, spb::detail::proto_field_bytes auto &value, wire_type type)
{
    check_wire_type(stream, type, wire_type::length_delimited);

    if constexpr (mode.max_size)
    {
        if (!spb::detail::check_size(stream, stream.size(), mode.max_size)) [[unlikely]]
            return;
    }

    if constexpr (spb::detail::proto_field_bytes_resizable<decltype(value)>)
    {
        value.resize(stream.size());
    }
    else
    {
        if (stream.size() != value.size()) [[unlikely]]
        {
            stream.set_error(spb::status::invalid_bytes_size);
            return;
        }
    }
    stream.read_exact(value.data(), stream.size());
}

template <serialize_mode mode, spb::detail::proto_label_repeated Container>
void deserialize_packed(auto &stream, Container &value)
{
    static_assert(is_packed(mode.encoder));

    while (!stream.empty())
    {
        if constexpr (mode.max_count)
        {
            if (!spb::detail::check_count(stream, value.size() + 1, mode.max_count)) [[unlikely]]
                return;
        }

        if constexpr (std::is_same_v<typename Container::value_type, bool>)
        {
            value.emplace_back(read_varint<bool>(stream));
        }
        else
        {
            deserialize<reset_packed(mode)>(stream, value.emplace_back(), to_wire_type(mode.encoder));
        }
    }
}

template <serialize_mode mode, spb::detail::proto_label_repeated_fixed_size Container>
void deserialize_packed(auto &stream, Container &value)
{
    static_assert(is_packed(mode.encoder));

    using value_type = typename Container::value_type;

    for (std::size_t i = 0; i < value.size(); i++)
    {
        if constexpr (std::is_same_v<value_type, bool>)
        {
            value[i] = read_varint<bool>(stream);
        }
        else
        {
            value_type tmp{};
            deserialize<reset_packed(mode)>(stream, tmp, to_wire_type(mode.encoder));
            value[i] = tmp;
        }
    }
    spb::detail::check_if_empty(stream, stream);
}

template <serialize_mode mode, spb::detail::proto_label_repeated_fixed_size Container>
void deserialize(auto &stream, Container &value, wire_type type)
{
    static_assert(is_packed(mode.encoder), "repeated field with fixed size has to have attribute 'packed'");

    check_wire_type(stream, type, wire_type::length_delimited);
    deserialize_packed<mode>(stream, value);
}

template <serialize_mode mode, spb::detail::proto_label_repeated Container>
void deserialize(auto &stream, Container &value, wire_type type)
{
    if constexpr (is_packed(mode.encoder))
    {
        deserialize_packed<mode>(stream, value);
    }
    else
    {
        if constexpr (mode.max_count)
        {
            if (!spb::detail::check_count(stream, value.size() + 1, mode.max_count)) [[unlikely]]
                return;
        }

        if constexpr (std::is_same_v<typename Container::value_type, bool>)
        {
            value.emplace_back(read_varint<bool>(stream));
        }
        else
        {
            deserialize<mode>(stream, value.emplace_back(), type);
        }
    }
}

template <serialize_mode mode>
void deserialize(auto &stream, spb::detail::proto_map auto &value, wire_type type)
{
    using map_type    = std::remove_cvref_t<decltype(value)>;
    using key_type    = typename map_type::key_type;
    using mapped_type = typename map_type::mapped_type;

    constexpr auto key_encoder   = serialize_mode{.encoder = mode.encoder};
    constexpr auto value_encoder = serialize_mode{.encoder = mode.encoder2};

    check_wire_type(stream, type, wire_type::length_delimited);

    auto pair                 = std::pair<key_type, mapped_type>();
    auto key_or_value_defined = false;
    while (!stream.empty())
    {
        const auto tag          = tag_type(read_varint<std::uint32_t>(stream));
        const auto field_number = field_from_tag(tag);
        const auto field_type   = wire_type_from_tag(tag);

        check_tag(stream, tag);

        switch (field_number)
        {
        case 1:
            if constexpr (std::is_integral_v<key_type>)
            {
                deserialize<key_encoder>(stream, pair.first, field_type);
            }
            else
            {
                if (field_type == wire_type::length_delimited)
                {
                    const auto size = read_varint<std::uint32_t>(stream);
                    auto substream  = stream.sub_stream(size);
                    deserialize<key_encoder>(substream, pair.first, field_type);
                    stream.set_error(substream.status);
                    spb::detail::check_if_empty(stream, substream);
                }
                else
                {
                    deserialize<key_encoder>(stream, pair.first, field_type);
                }
            }
            key_or_value_defined = true;
            break;
        case 2:
            if constexpr (spb::detail::proto_field_number<mapped_type>)
            {
                deserialize<value_encoder>(stream, pair.second, field_type);
            }
            else
            {
                if (field_type == wire_type::length_delimited)
                {
                    const auto size = read_varint<std::uint32_t>(stream);
                    auto substream  = stream.sub_stream(size);
                    deserialize<value_encoder>(substream, pair.second, field_type);
                    stream.set_error(substream.status);
                    spb::detail::check_if_empty(stream, substream);
                }
                else [[unlikely]]
                {
                    stream.set_error(spb::status::invalid_input_stream);
                }
            }
            key_or_value_defined = true;
            break;
        default:
            stream.set_error(spb::status::invalid_input_stream);
        }
    }
    if (key_or_value_defined) [[likely]]
    {
        value.insert(std::move(pair));
    }
}

template <serialize_mode mode, std::size_t ordinal, typename T>
void deserialize_variant(auto &stream, T &variant, wire_type type)
{
    deserialize<mode>(stream, variant.template emplace<ordinal>(), type);
}

template <serialize_mode>
void deserialize(auto &stream, spb::detail::proto_message auto &value, wire_type type)
{
    check_wire_type(stream, type, wire_type::length_delimited);

    while (!stream.empty())
    {
        const auto tag = read_tag_or_eof(stream);
        if (tag == tag_type::eof)
            return;

        const auto field_type = wire_type_from_tag(tag);
        if (field_type == wire_type::length_delimited)
        {
            const auto size = read_varint<std::uint32_t>(stream);
            auto substream  = stream.sub_stream(size);
            deserialize_value(substream, value, tag);
            stream.set_error(substream.status);
            spb::detail::check_if_empty(stream, substream);
        }
        else
        {
            deserialize_value(stream, value, tag);
        }
    }
}
template <serialize_mode mode> void deserialize(auto &stream, spb::detail::proto_message auto &value)
{
    return deserialize<mode>(stream, value, wire_type::length_delimited);
}

void skip(auto &stream, wire_type type)
{
    switch (type)
    {
    case wire_type::varint:
        return (void)read_varint<std::uint64_t>(stream);
    case wire_type::length_delimited:
        return stream.skip(stream.size());
    case wire_type::fixed32:
        return stream.skip(sizeof(std::uint32_t));
    case wire_type::fixed64:
        return stream.skip(sizeof(std::uint64_t));
    default:
        stream.set_error(spb::status::invalid_wire_type);
    }
}
} // namespace spb::pb::detail
