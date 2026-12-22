#pragma once
#include <vector>
#include <cstddef>
#include "data/entities/Transaction.hpp"

namespace penguEats
{
    // ToDo: append, restore, all, last
    class TransactionRepository
    {
    public:
        int add(Transaction tx);
        void restore(const Transaction &tx);
        const std::vector<Transaction> &all() const;
        std::vector<Transaction> findByIngredient(int ingredientId) const;
        std::size_t size() const;
        const Transaction *last() const;
        bool removeLast();
        void clear();

    private:
        std::vector<Transaction> _items;
        int _nextId = 1;
    };
}