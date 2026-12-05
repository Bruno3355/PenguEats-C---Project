#pragma once
#include <string>
#include "data/entities/Types.hpp"

namespace penguEats {
    struct LogEntry {
        int id = 0;
        TimePoint timestamp{};
        EntityType entityType = EntityType::Ingredient;
        int entityId = 0;
        Action action = Action::Create;
        std::string details;
    };
}