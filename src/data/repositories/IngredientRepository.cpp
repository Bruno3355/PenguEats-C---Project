#include "data/repositories/IngredientRepository.hpp"
#include <algorithm>
#include <utility>

namespace penguEats
{

    int IngredientRepository::add(Ingredient ingredient)
    {
        ingredient.id = _nextId++;
        const int id = ingredient.id;
        _items.emplace(id, std::move(ingredient));
        return id;
    }

    void IngredientRepository::restore(const Ingredient &ingredient)
    {
        _items[ingredient.id] = ingredient;
        _nextId = std::max(_nextId, ingredient.id + 1); // prevents conflict of Id's
    }

    const Ingredient *IngredientRepository::find(int id) const
    {
        const auto it = _items.find(id);
        return it != _items.end() ? &it->second : nullptr;
    }

    Ingredient *IngredientRepository::findMutable(int id)
    {
        const auto it = _items.find(id);
        return it != _items.end() ? &it->second : nullptr;
    }

    std::vector<Ingredient> IngredientRepository::all() const
    {
        std::vector<Ingredient> result;
        result.reserve(_items.size());
        for (const auto &entry : _items)
        {
            result.push_back(entry.second);
        }
        std::sort(result.begin(), result.end(), [](const Ingredient &a, const Ingredient &b)
                  { return a.id < b.id; });
        return result;
    }

    std::size_t IngredientRepository::size() const
    {
        return _items.size();
    }

    // Remember to later request confirmation from the user before clearing the ingredients (prevent user mistake)
    void IngredientRepository::clear()
    {
        _items.clear();
        _nextId = 1;
    }
}