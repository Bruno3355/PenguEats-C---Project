#pragma once
#include <mutex>
#include "data/repositories/IngredientRepository.hpp"
#include "data/repositories/LogEntryRepository.hpp"
#include "data/repositories/SupplierRepository.hpp"
#include "data/repositories/TransactionRepository.hpp"

namespace penguEats
{
    class DataStore
    {
    public:
        SupplierRepository suppliers;
        IngredientRepository ingredients;
        TransactionRepository transactions;
        LogEntryRepository logs;

        std::mutex &mutex() const
        {
            return _mutex;
        }

        void clear()
        {
            suppliers.clear();
            ingredients.clear();
            transactions.clear();
            logs.clear();
        }

    private:
        mutable std::mutex _mutex;
    };

};