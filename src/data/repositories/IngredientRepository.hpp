#pragma once
#include <cstddef>
#include <unordered_map>
#include <vector>
#include "data/entities/Ingredient.hpp"

namespace penguEats
{
    class IngredientRepository
    {
    public:
        int add(Ingredient ingredient);
        void restore(const Ingredient &ingredient);
        const Ingredient *find(int id) const; // read only
        Ingredient *findMutable(int id);      // read and change
        std::vector<Ingredient> all() const;
        std::size_t size() const;
        void clear();

    private:
        std::unordered_map<int, Ingredient> _items;
        int _nextId = 1;
    };
}