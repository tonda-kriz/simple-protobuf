#include <algorithm>
#include <cctype>
#include <spb/json/deserialize.hpp>
#include <spb/json/serialize.hpp>
#include <stdexcept>
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include <spb/json/base64.h>

namespace
{
auto base64_encode_size(std::string_view value) -> size_t
{
    auto stream = spb::json::detail::ostream_buffer{nullptr, {}};
    spb::json::detail::base64_encode(stream,
                                     {reinterpret_cast<const std::byte *>(value.data()), value.size()});
    return stream.size;
}

auto base64_encode(std::string_view value) -> std::string
{
    auto encode_size = base64_encode_size(value);
    auto result      = std::string(encode_size, '\0');
    auto stream      = spb::json::detail::ostream_buffer{reinterpret_cast<uint8_t *>(result.data()), {}};
    spb::json::detail::base64_encode(stream,
                                     {reinterpret_cast<const std::byte *>(value.data()), value.size()});
    return result;
}

auto generate_random_bytes(size_t size) -> std::string
{
    auto result = std::string(size, 0);
    for (auto &c : result)
    {
        c = (char)rand();
    }
    return result;
}

auto base64_decode(std::string_view value) -> std::string
{
    auto stream = spb::json::detail::istream_buffer(value.data(), value.size());
    auto result = std::vector<std::byte>();

    if (spb::json::detail::base64_decode_string(result, stream) != spb::status::ok)
        throw std::runtime_error("invalid base64");

    REQUIRE(stream.empty());
    REQUIRE(!stream.has_error());

    return {std::string(reinterpret_cast<const char *>(result.data()),
                        reinterpret_cast<const char *>(result.data() + result.size()))};
}

template <size_t N> auto base64_decode_fixed(std::string_view value) -> std::string
{
    auto stream = spb::json::detail::istream_buffer(value.data(), value.size());
    auto result = std::array<std::byte, N>();

    if (spb::json::detail::base64_decode_string(result, stream) != spb::status::ok)
        throw std::runtime_error("invalid base64");

    REQUIRE(stream.empty());
    REQUIRE(!stream.has_error());

    return {std::string(reinterpret_cast<const char *>(result.data()),
                        reinterpret_cast<const char *>(result.data() + result.size()))};
}

} // namespace

TEST_CASE("base64")
{
    SUBCASE("base64_encode")
    {
        CHECK(base64_encode("hello world") == "aGVsbG8gd29ybGQ=");

        CHECK(base64_encode("") == "");
        CHECK(base64_encode("f") == "Zg==");
        CHECK(base64_encode("fo") == "Zm8=");
        CHECK(base64_encode("foo") == "Zm9v");
        CHECK(base64_encode("foob") == "Zm9vYg==");
        CHECK(base64_encode("fooba") == "Zm9vYmE=");
        CHECK(base64_encode("foobar") == "Zm9vYmFy");
    }
    SUBCASE("base64_decode")
    {
        SUBCASE("invalid")
        {
            CHECK_THROWS(base64_decode(R"(")"));
            CHECK_THROWS(base64_decode(R"("Zg=")"));
            CHECK_THROWS(base64_decode(R"("Zg")"));
            CHECK_THROWS(base64_decode(R"("Z")"));
            CHECK_THROWS(base64_decode(R"("Zg==)"));
        }

        CHECK(base64_decode(R"("")") == "");
        CHECK(base64_decode(R"("Zg==")") == "f");
        CHECK(base64_decode(R"("Zm8=")") == "fo");
        CHECK(base64_decode(R"("Zm9v")") == "foo");
        CHECK(base64_decode(R"("Zm9vYg==")") == "foob");
        CHECK(base64_decode(R"("Zm9vYmE=")") == "fooba");
        CHECK(base64_decode(R"("Zm9vYmFy")") == "foobar");
        CHECK(base64_decode_fixed<6>(R"("Zm9vYmFy")") == "foobar");
        CHECK_THROWS(base64_decode_fixed<5>(R"("Zm9vYmFy")"));
        CHECK_THROWS(base64_decode_fixed<7>(R"("Zm9vYmFy")"));
        CHECK_THROWS(base64_decode_fixed<3>(R"("Zm9vYmFy")"));
        CHECK_THROWS(base64_decode(R"("Zm9vY!Fy")"));
        CHECK_THROWS(base64_decode(R"("Zm9vY^Fy")"));
        CHECK_THROWS(base64_decode(R"("!m9vYmFy")"));
        CHECK_THROWS(base64_decode(R"("&m9vYmFy")"));
    }
    SUBCASE("encode/decode")
    {
        const auto buffer_max_size = spb::io::buffered_reader::BUFFER_SIZE * 10;
        for (auto i = 8U; i <= buffer_max_size; i++)
        {
            srand(i);

            auto bytes   = generate_random_bytes(i);
            auto encoded = base64_encode(bytes);
            CHECK((encoded.size() % 4) == 0);
            CHECK(std::all_of(encoded.begin(), encoded.end(), isprint));
            {
                auto decoded = base64_decode('"' + encoded + '"');
                CHECK(decoded == bytes);
            }
            if (i == 8)
            {
                auto decoded = base64_decode_fixed<8>('"' + encoded + '"');
                CHECK(decoded == bytes);
            }
            if (i == buffer_max_size)
            {
                auto decoded = base64_decode_fixed<buffer_max_size>('"' + encoded + '"');
                CHECK(decoded == bytes);
            }
        }
    }
}
