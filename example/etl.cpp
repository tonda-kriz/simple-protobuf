#include "spb/pb.hpp"
#include <cstdio>
#include <new>
#include <proto/etl.pb.h>

// Look into example/proto/etl.proto and example/generated/etl.pb.h

auto create_command(std::uint8_t arg) -> ETL::Example::Command
{
    return {
        .command_id = std::uint8_t(ETL::Example::Command::CMD::CMD_READ),
        .arg        = arg,
        .in_flag    = 1,
        .out_flag   = 0,
    };
}

auto main(int, char *[]) -> int
{
    constexpr std::size_t buffer_size = 256;
    char buffer[buffer_size];

    const auto message = create_command(23);
    if (spb::pb::serialize_size(message) > buffer_size)
        return 1;

    const auto status = spb::pb::serialize(message, buffer, std::nothrow);
    if (!status)
        return 2;

    printf("sizeof(ETL::Example::Command): %u, serialized to %u bytes\n",
           std::uint32_t(sizeof(ETL::Example::Command)), std::uint32_t(status.bytes));

    return 0;
}
