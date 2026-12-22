#include "data/repositories/TransactionRepository.hpp"
#include <algorithm>
#include <utility>

namespace penguEats
{
    int TransactionRepository::add(Transaction tx)
    {
        tx.id = _nextId++;
        const int id = tx.id;
        _items.push_back(std::move(tx));
        return id;
    }

    void TransactionRepository::restore(const Transaction &tx)
    {
        _items.push_back(tx);
        _nextId = std::max(_nextId, tx.id + 1);
    }

    const std::vector<Transaction> &TransactionRepository::all() const
    {
        return _items;
    }

    std::vector<Transaction> TransactionRepository::findByIngredient(int ingredientId) const
    {
        std::vector<Transaction> result;
        for (const auto &entry : _items)
        {
            if (entry.ingredientId == ingredientId)
            {
                result.push_back(entry);
            }
        }
        return result;
    }

    std::size_t TransactionRepository::size() const
    {
        return _items.size();
    }

    void TransactionRepository::clear()
    {
        _items.clear();
        _nextId = 1;
    }

    const Transaction *TransactionRepository::last() const
    {
        return _items.empty() ? nullptr : &_items.back();
    }

    bool TransactionRepository::removeLast()
    {
        if (_items.empty())
        {
            return false;
        }

        _items.pop_back();
        return true;
    }

}