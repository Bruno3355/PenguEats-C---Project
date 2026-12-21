#include "logic/InventoryService.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <utility>

namespace penguEats
{

    namespace
    {
        std::string toLowerCopy(std::string_view text)
        {
            std::string result(text);
            std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c)
                           { return static_cast<char>(std::tolower(c)); });
            return result;
        }

        std::string formatCost(double value)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2) << value;
            return oss.str();
        }

        bool isValidIngredientInput(const IngredientInput &input, std::string &errorMessage)
        {
            auto fail = [&](const char *message)
            {
                errorMessage = message;
                return false;
            };

            if (input.name.empty())
                return fail("Ingredient name cannot be empty.");
            if (std::isnan(input.cost) || std::isinf(input.cost) || input.cost < 0.0)
                return fail("Ingredient cost must not be a negative number.");
            if (input.quantity < 0)
                return fail("Ingredient quantity must not be negative.");
            if (input.minStock < 0)
                return fail("Minimum stock must not be negative.");
            if (input.supplierId < 0)
                return fail("Supplier ID must not be negative.");

            return true;
        }
    };

    InventoryService::InventoryService(DataStore &store, const FileStorage &storage) : _store(store), _storage(storage) {};

    void InventoryService::appendLog(EntityType entityType,
                                     int entityId,
                                     Action action,
                                     const std::string &details)
    {
        LogEntry entry{};
        entry.timestamp = std::chrono::system_clock::now();
        entry.entityType = entityType;
        entry.entityId = entityId;
        entry.action = action;
        entry.details = details;
        _store.logs.add(std::move(entry));
    }

    bool InventoryService::persist() const
    {
        return _storage.save(_store);
    }

    // Suppliers:
    ServiceResult InventoryService::createSupplier(const std::string &name, const std::string &contact)
    {
        if (name.empty())
        {
            return {false, "Supplier name cannot be empty.", 0};
        }

        int newId = 0;
        {
            std::scoped_lock lock(_store.mutex());
            Supplier supplier{};
            supplier.name = name;
            supplier.contact = contact;
            newId = _store.suppliers.add(std::move(supplier));
            appendLog(EntityType::Supplier, newId, Action::Create, "Created supplier '" + name + "'");
        }

        if (!persist()) // Ec error false -> true
        {
            return {false, "Supplier created in memory, but saving to disk failed.", newId};
        }

        return {true, "Supplier created.", newId};
    }

    ServiceResult InventoryService::updateSupplier(int id, const std::string &name, const std::string &contact)
    {
        if (id <= 0)
        {
            return {false, "Invalid supplier ID.", 0};
        }

        if (name.empty())
        {
            return {false, "Supplier name cannot be empty.", id};
        }

        {
            std::scoped_lock lock(_store.mutex());
            Supplier *existing = _store.suppliers.findMutable(id);
            if (existing == nullptr)
            {
                return {false, "Supplier not found.", id};
            }
            existing->name = name;
            existing->contact = contact;
            appendLog(EntityType::Supplier, id, Action::Update, "Updated supplier '" + name + "'");
        }

        if (!persist())
        {
            return {false, "Supplier updated in memory, but saving to disk failed", id};
        }

        return {true, "Supplier updated.", id};
    }

    ServiceResult InventoryService::removeSupplier(int id)
    {
        if (id <= 0)
        {
            return {false, "Invalid supplier ID", 0};
        }

        {
            std::scoped_lock lock(_store.mutex());
            auto existing = _store.suppliers.find(id);
            if (!existing)
            {
                return {false, "Supplier not found.", id};
            }

            for (const auto &ing : _store.ingredients.all())
            {
                if (ing.active && ing.supplierId == id)
                {
                    return {false, "Cannot remove supplier while active ingredients reference it.", id};
                }
            }
            const std::string supplierName = existing->name;
            _store.suppliers.remove(id);
            appendLog(EntityType::Supplier, id, Action::Remove, "Removed supplier '" + supplierName + "'");
        }

        if (!persist())
        {
            return {false, "Supplier removed in memory, but saving to disk failed.", id};
        }

        return {true, "Supplier removed.", id};
    }

    std::vector<Supplier> InventoryService::listSuppliers() const
    {
        std::scoped_lock lock(_store.mutex());
        const auto &items = _store.suppliers.all();
        return std::vector<Supplier>(items.begin(), items.end());
    }
}