#pragma once
#include <string>
#include "data/entities/Types.hpp"

namespace penguEats
{
    struct LogEntry
    {
        // Reminder: Whenever create a new data member, also update FileStorage.cpp
        int id = 0;
        TimePoint timestamp{};
        EntityType entityType = EntityType::Ingredient;
        int entityId = 0;
        Action action = Action::Create;
        std::string details;
    };
}