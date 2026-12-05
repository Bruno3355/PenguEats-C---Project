#pragma once
#include <string>
#include "data/entities/Types.hpp"

namespace penguEats
{

    struct Transaction
    {
        int id = 0;
        int ingredientId = 0;
        TxType type = TxType::In;
        int supplierId = 0;
        int amount = 0;
        std::string note;
        TimePoint timestamp{};
    };

}