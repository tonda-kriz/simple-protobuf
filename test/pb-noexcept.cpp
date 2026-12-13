#include "spb/json/options.h"
#include "spb/pb/serialize.hpp"
#include <name.pb.h>
#include <new>
#include <person.pb.h>
#include <proto/array.pb.h>
#include <proto/enum.pb.h>
#include <proto/map.pb.h>
#include <proto/options.pb.h>
#include <proto/simd.pb.h>
#include <reserved.pb.h>
#include <scalar.pb.h>
#include <spb/pb.hpp>
#include <string>
#include <string_view>

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

namespace PhoneBook
{
auto operator==(const Person::PhoneNumber &lhs, const Person::PhoneNumber &rhs) noexcept -> bool
{
    return lhs.number == rhs.number && lhs.type == rhs.type;
}

auto operator==(const Person &lhs, const Person &rhs) noexcept -> bool
{
    return lhs.name == rhs.name && lhs.id == rhs.id && lhs.email == rhs.email && lhs.phones == rhs.phones;
}
} // namespace PhoneBook

namespace
{
auto add_length_prepfix(std::string_view protobuf) -> std::string
{
    uint8_t buffer[12];
    auto stream = spb::pb::detail::ostream_buffer(buffer);
    spb::pb::detail::serialize_varint(stream, protobuf.size());
    return std::string((char *)buffer, stream.p_buffer - buffer) + std::string(protobuf);
}

template <typename T> void pb_test(const T &value, std::string_view protobuf)
{
    const auto protobuf_length_prefixed = add_length_prepfix(protobuf);

    {
        auto serialized = std::vector<std::byte>();
        CHECK(spb::pb::serialize(value, serialized, std::nothrow));
        CHECK(serialized.size() == protobuf.size());
        auto proto = std::string_view((char *)serialized.data(), serialized.size());
        CHECK(proto == protobuf);
    }

    {
        auto serialized = std::vector<std::byte>();
        CHECK(spb::pb::serialize(value, serialized, std::nothrow, {.delimited = true}));
        CHECK(serialized.size() == protobuf_length_prefixed.size());
        auto proto = std::string_view((char *)serialized.data(), serialized.size());
        CHECK(proto == protobuf_length_prefixed);
    }

    {
        auto serialized = std::string();
        CHECK(spb::pb::serialize(value, serialized, std::nothrow));
        CHECK(serialized == protobuf);
        auto size = spb::pb::serialize_size(value);
        CHECK(size == protobuf.size());
    }

    {
        auto serialized = std::string();
        CHECK(spb::pb::serialize(value, serialized, std::nothrow, {.delimited = true}));
        CHECK(serialized == protobuf_length_prefixed);
        auto size = spb::pb::serialize_size(value, {.delimited = true});
        CHECK(size == protobuf_length_prefixed.size());
    }

    {
        auto serialized = std::string();
        auto writer     = [&serialized](const void *data, size_t size)
        {
            serialized.append((char *)data, size);
            return true;
        };
        auto status = spb::pb::serialize(value, writer, std::nothrow);
        CHECK(status);
        auto size = spb::pb::serialize_size(value);
        CHECK(status.bytes == size);
        CHECK(serialized == protobuf);
        CHECK(size == protobuf.size());
    }

    {
        auto serialized = std::string();
        auto writer     = [&serialized](const void *data, size_t size)
        {
            serialized.append((char *)data, size);
            return true;
        };
        auto status = spb::pb::serialize(value, writer, std::nothrow, {.delimited = true});
        CHECK(status);
        auto size = spb::pb::serialize_size(value, {.delimited = true});
        CHECK(status.bytes == size);
        CHECK(serialized == protobuf_length_prefixed);
        CHECK(size == protobuf_length_prefixed.size());
    }

    {
        T deserialized{};
        CHECK(spb::pb::deserialize(deserialized, protobuf, std::nothrow));
        CHECK(deserialized == value);
    }

    {
        T deserialized{};
        CHECK(
            spb::pb::deserialize(deserialized, protobuf_length_prefixed, std::nothrow, {.delimited = true}));
        CHECK(deserialized == value);
    }

    {
        auto deserialized = T();
        auto reader       = [protobuf](void *data, size_t size) mutable
        {
            const auto copy_size = std::min(protobuf.size(), size);
            memcpy(data, protobuf.data(), copy_size);
            protobuf.remove_prefix(copy_size);
            return copy_size;
        };
        auto status = spb::pb::deserialize(deserialized, reader, std::nothrow);
        CHECK(status);
        CHECK(status.bytes == protobuf.size());
        CHECK(deserialized == value);
    }

    {
        auto deserialized = T();
        auto reader = [protobuf = std::string_view(protobuf_length_prefixed)](void *data, size_t size) mutable
        {
            const auto copy_size = std::min(protobuf.size(), size);
            memcpy(data, protobuf.data(), copy_size);
            protobuf.remove_prefix(copy_size);
            return copy_size;
        };
        auto status = spb::pb::deserialize(deserialized, reader, std::nothrow, {.delimited = true});
        CHECK(status);
        CHECK(status.bytes == protobuf_length_prefixed.size());
        CHECK(deserialized == value);
    }
}

template <typename T>
void json_test(const T &value, std::string_view json, const spb::json::serialize_options &options = {})
{
    {
        auto serialized = std::string();
        auto status     = spb::json::serialize(value, serialized, std::nothrow, options);
        CHECK(status);
        CHECK(status.bytes == json.size());
        CHECK(serialized == json);
    }

    {
        auto serialized = std::string();
        auto writer     = [&serialized](const void *data, size_t size)
        {
            serialized.append((char *)data, size);
            return true;
        };
        auto status = spb::json::serialize(value, writer, std::nothrow, options);
        CHECK(status.bytes == json.size());
        CHECK(serialized == json);
    }

    {
        auto deserialized = T();
        CHECK(spb::json::deserialize(deserialized, json, std::nothrow));
        CHECK(deserialized == value);
    }
    {
        auto deserialized = T();
        auto reader       = [json](void *data, size_t size) mutable
        {
            const auto copy_size = std::min(json.size(), size);
            memcpy(data, json.data(), copy_size);
            json.remove_prefix(copy_size);
            return copy_size;
        };
        auto status = spb::json::deserialize(deserialized, reader, std::nothrow);
        CHECK(status.bytes == json.size());
        CHECK(deserialized == value);
    }
}

template <typename T>
void pb_json_test(const T &value, std::string_view protobuf, std::string_view json,
                  const spb::json::serialize_options &options = {})
{
    SUBCASE("pb")
    {
        pb_test(value, protobuf);
    }
    SUBCASE("json")
    {
        json_test(value, json, options);
    }
}
} // namespace
using namespace std::literals;

TEST_CASE("protobuf")
{
    pb_json_test(
        PhoneBook::Person{
            .name   = "John Doe",
            .id     = 123,
            .email  = "QXUeh@example.com",
            .phones = {PhoneBook::Person::PhoneNumber{
                .number = "555-4321",
                .type   = PhoneBook::Person::PhoneType::HOME,
            }},
        },
        "\x0a\x08John Doe\x10\x7b\x1a\x11QXUeh@example.com\x22\x0c\x0A\x08"
        "555-4321\x10\x01",
        R"({"name":"John Doe","id":123,"email":"QXUeh@example.com","phones":[{"number":"555-4321","type":"HOME"}]})");

    PhoneBook::Person person;
    CHECK_FALSE(spb::pb::deserialize(person,
                                     "\x0a\x08John Doe\x10\x7b\x1a\x11QXUeh@example.com\x22\x0d\x0A\x08"
                                     "555-4321\x10\x010\x00"sv,
                                     std::nothrow));
}
