#include "data/entities/Types.hpp"

namespace penguEats
{

    std::optional<Category> parseCategory(std::string_view text)
    {
        if (text == "Protein")
            return Category::Protein;
        if (text == "Mineral")
            return Category::Mineral;
        if (text == "Additive")
            return Category::Additive;
        if (text == "Supplement")
            return Category::Supplement;
        if (text == "Other")
            return Category::Other;
        return std::nullopt;
    }

    std::optional<Freshness> parseFreshness(std::string_view text)
    {
        if (text == "Fresh")
            return Freshness::Fresh;
        if (text == "Dried")
            return Freshness::Dried;
        if (text == "Frozen")
            return Freshness::Frozen;
        return std::nullopt;
    }

    std::optional<TxType> parseTxType(std::string_view text)
    {
        if (text == "In")
            return TxType::In;
        if (text == "Out")
            return TxType::Out;
        if (text == "Adjust")
            return TxType::Adjust;
        return std::nullopt;
    }

    std::optional<EntityType> parseEntityType(std::string_view text)
    {
        if (text == "Supplier")
            return EntityType::Supplier;
        if (text == "Ingredient")
            return EntityType::Ingredient;
        if (text == "Transaction")
            return EntityType::Transaction;
        return std::nullopt;
    }

    std::optional<Action> parseAction(std::string_view text)
    {
        if (text == "Create")
            return Action::Create;
        if (text == "Update")
            return Action::Update;
        if (text == "Remove")
            return Action::Remove;
        if (text == "Record")
            return Action::Record;
        if (text == "Undo")
            return Action::Undo;
        return std::nullopt;
    }

    std::string_view toString(Category value)
    {
        switch (value)
        {
        case Category::Protein:
            return "Protein";

        case Category::Mineral:
            return "Mineral";

        case Category::Additive:
            return "Additive";

        case Category::Supplement:
            return "Supplement";

        case Category::Other:
            return "Other";
        }
        return "Other";
    }

    std::string_view toString(Freshness value)
    {
        switch (value)
        {
        case Freshness::Fresh:
            return "Fresh";

        case Freshness::Dried:
            return "Dried";

        case Freshness::Frozen:
            return "Frozen";
        }
        return "Other";
    }

    std::string_view toString(TxType value)
    {
        switch (value)
        {
        case TxType::In:
            return "In";

        case TxType::Out:
            return "Out";

        case TxType::Adjust:
            return "Adjust";
        }
        return "Other";
    }

    std::string_view toString(EntityType value)
    {
        switch (value)
        {
        case EntityType::Supplier:
            return "Supplier";

        case EntityType::Ingredient:
            return "Ingredient";

        case EntityType::Transaction:
            return "Transaction";
        }
        return "Other";
    }

    std::string_view toString(Action value)
    {
        switch (value)
        {
        case Action::Create:
            return "Create";

        case Action::Update:
            return "Update";

        case Action::Remove:
            return "Remove";

        case Action::Record:
            return "Record";

        case Action::Undo:
            return "Undo";
        }
        return "Other";
    }
}