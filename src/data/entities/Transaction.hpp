#pragma once
#include <string>
#include "data/entities/Types.hpp"

namespace penguEats
{

    struct Transaction
    {
        // Reminder: Whenever create a new data member, also update FileStorage.cpp
        int id = 0;
        int ingredientId = 0;
        TxType type = TxType::In;
        int supplierId = 0;
        int amount = 0;
        std::string note;
        TimePoint timestamp{};
    };

}