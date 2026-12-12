#pragma once
#include <chrono>
#include <optional>
#include <string_view>

namespace penguEats
{
    using TimePoint = std::chrono::system_clock::time_point;

    // Reminder: Whenever change an enum, also change the FileStorage.cpp file (respective toString method)
    enum class Category
    {
        Protein,
        Mineral,
        Additive,
        Supplement,
        Other
    };
    enum class Freshness
    {
        Fresh,
        Dried,
        Frozen
    };
    enum class TxType
    {
        In,
        Out,
        Adjust
    };
    enum class EntityType
    {
        Supplier,
        Ingredient,
        Transaction
    };
    enum class Action
    {
        Create,
        Update,
        Remove,
        Record,
        Undo
    };

    std::string_view toString(Category value);
    std::string_view toString(Freshness value);
    std::string_view toString(TxType value);
    std::string_view toString(EntityType value);
    std::string_view toString(Action value);

    std::optional<Category> parseCategory(std::string_view text);
    std::optional<Freshness> parseFreshness(std::string_view text);
    std::optional<TxType> parseTxType(std::string_view text);
    std::optional<EntityType> parseEntityType(std::string_view text);
    std::optional<Action> parseAction(std::string_view text);
}