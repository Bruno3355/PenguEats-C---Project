#pragma once
#include <string>
#include "data/entities/Types.hpp"

namespace penguEats
{
    struct Ingredient
    {
        // Reminder: Whenever create a new data member, also update FileStorage.cpp and InventoryService.hpp
        int id = 0;
        bool active = true;
        std::string name;
        std::string description;
        Category category = Category::Other;
        Freshness freshness = Freshness::Fresh;
        TimePoint expiresAt{};
        double cost = 0.0;
        int quantity = 0;
        int minStock = 0;
        int supplierId = 0;
        TimePoint createdAt{};
    };
}