#pragma once
#include <unordered_map>
#include <vector>
#include <cstddef>
#include "data/entities/Supplier.hpp"

namespace penguEats
{
    // ToDo: add, find, all, restore
    class SupplierRepository
    {
    public:
        int add(Supplier supplier);
        void restore(const Supplier &supplier);
        const Supplier *find(int id) const; // read only
        Supplier *findMutable(int id);
        std::vector<Supplier> all() const;
        std::size_t size() const;
        bool remove(int id);
        void clear();

    private:
        std::unordered_map<int, Supplier> _items;
        int _nextId = 1;
    };
}