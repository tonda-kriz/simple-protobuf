#include "common.h"
#include <new>
#include <string>

int main()
{
    std::string buffer;
    const auto book = init_message();
    const auto size = spb::pb::serialize(book, buffer, std::nothrow);
    return size ? 0 : 1;
}
