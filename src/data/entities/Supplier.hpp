#pragma once
#include <string>

namespace penguEats
{

    struct Supplier
    {
        // Reminder: Whenever create a new data member, also update FileStorage.cpp
        int id = 0;
        std::string name;
        std::string contact;
    };
}