#include <new>
#define ANKERL_NANOBENCH_IMPLEMENT
#include "../nanobench.h"
#include "common.h"
#include <string>

int main()
{
    std::string buffer;
    buffer.reserve(1024);

    const auto book = init_message();

    ankerl::nanobench::Bench().minEpochIterations(100000).run(
        "spb-pb-serialize",
        [&]
        {
            const auto status = spb::pb::serialize(book, buffer, std::nothrow);
            ankerl::nanobench::doNotOptimizeAway(status);
        });

    ankerl::nanobench::Bench().minEpochIterations(100000).run(
        "spb-pb-init-serialize",
        [&buffer]
        {
            const auto book   = init_message();
            const auto status = spb::pb::serialize(book, buffer, std::nothrow);
            ankerl::nanobench::doNotOptimizeAway(status);
        });

    ankerl::nanobench::Bench().minEpochIterations(100000).run(
        "spb-pb-deserialize",
        [&]
        {
            AddressBook book;
            const auto status = spb::pb::deserialize(book, buffer, std::nothrow);
            ankerl::nanobench::doNotOptimizeAway(status);
        });

    ankerl::nanobench::Bench().minEpochIterations(100000).run(
        "spb-json-serialize",
        [&]
        {
            const auto status = spb::json::serialize(book, buffer, std::nothrow);
            ankerl::nanobench::doNotOptimizeAway(status);
        });

    ankerl::nanobench::Bench().minEpochIterations(100000).run(
        "spb-json-init-serialize",
        [&buffer]
        {
            const auto book = init_message();
            auto status     = spb::json::serialize(book, buffer, std::nothrow);
            ankerl::nanobench::doNotOptimizeAway(status);
        });

    ankerl::nanobench::Bench().minEpochIterations(100000).run(
        "spb-json-deserialize",
        [&]
        {
            AddressBook book;
            const auto status = spb::json::deserialize(book, buffer, std::nothrow);
            ankerl::nanobench::doNotOptimizeAway(status);
        });
}
