#pragma once
#include <chrono>

namespace penguEats {
    using TimePoint = std::chrono::system_clock::time_point;

    enum class Category { Protein, Mineral, Additive, Supplement, Other};
    enum class Freshness { Fresh, Dried, Frozen};
    enum class TxType { In, Out,Adjust};
    enum class EntityType { Supplier, Ingredient, Transaction};
    enum class Action { Create, Update, Remove, Record, Undo};

}