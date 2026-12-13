#include "common.h"
#include <new>
#include <string>

int main()
{
    std::string buffer(127, '2');
    AddressBook book;
    const auto status = spb::json::deserialize(book, buffer, std::nothrow);
    return status ? 0 : 1;
}
