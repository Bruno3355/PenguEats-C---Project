#include "data/repositories/SupplierRepository.hpp"
#include <algorithm>

namespace penguEats
{
    int SupplierRepository::add(Supplier supplier)
    {
        supplier.id = _nextId++;
        const int id = supplier.id;
        _items.emplace(id, std::move(supplier));
        return id;
    }

    void SupplierRepository::restore(const Supplier &supplier)
    {
        _items[supplier.id] = supplier;
        _nextId = std::max(_nextId, supplier.id + 1);
    }

    const Supplier *SupplierRepository::find(int id) const
    {
        const auto item = _items.find(id);
        return item != _items.end() ? &item->second : nullptr;
    }

    Supplier *SupplierRepository::findMutable(int id)
    {
        const auto item = _items.find(id);
        return item != _items.end() ? &item->second : nullptr;
    }

    std::vector<Supplier> SupplierRepository::all() const
    {
        std::vector<Supplier> result;
        result.reserve(_items.size());
        for (const auto &entry : _items)
        {
            result.push_back(entry.second);
        }
        std::sort(result.begin(), result.end(), [](const Supplier &a, const Supplier &b)
                  { return a.id < b.id; });
        return result;
    }

    std::size_t SupplierRepository::size() const
    {
        return _items.size();
    }

    bool SupplierRepository::remove(int id)
    {
        return _items.erase(id) > 0;
    }

    void SupplierRepository::clear()
    {
        _items.clear();
        _nextId = 1;
    }
}