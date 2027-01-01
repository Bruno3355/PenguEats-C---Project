#include "logic/InventoryService.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <utility>
#include <string_view>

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

    // Ingredients
    ServiceResult InventoryService::createIngredient(const IngredientInput &input)
    {
        std::string errorMessage;
        if (!isValidIngredientInput(input, errorMessage))
        {
            return {false, errorMessage, 0};
        }

        int newId = 0;
        {
            std::scoped_lock lock(_store.mutex());
            if (input.supplierId > 0 && !_store.suppliers.find(input.supplierId))
            {
                return {false, "Referenced supplier does not exist.", 0};
            }

            const auto now = std::chrono::system_clock::now();
            Ingredient ing{};
            ing.active = true;
            ing.name = input.name;
            ing.description = input.description;
            ing.category = input.category;
            ing.freshness = input.freshness;
            ing.expiresAt = input.expiresAt;
            ing.cost = input.cost;
            ing.quantity = input.quantity;
            ing.minStock = input.minStock;
            ing.supplierId = input.supplierId;
            ing.createdAt = now;

            newId = _store.ingredients.add(std::move(ing));

            if (input.quantity > 0)
            {
                Transaction tx{};
                tx.ingredientId = newId;
                tx.type = TxType::In;
                tx.supplierId = input.supplierId;
                tx.amount = input.quantity;
                tx.note = "Initial stock";
                tx.timestamp = now;
                _store.transactions.add(std::move(tx));
            }

            appendLog(EntityType::Ingredient, newId, Action::Create, "Created ingredient '" + input.name + "' (qty=" + std::to_string(input.quantity) + ", cost=" + formatCost(input.cost) + ")");
        }
        if (!persist())
        {
            return {false, "Ingredient created in memory, but saving to disk failed.", newId};
        }

        return {true, "Ingredient created", newId};
    }

    ServiceResult InventoryService::updateIngredient(int id, const IngredientInput &input)
    {
        if (id <= 0)
        {
            return {false, "Invalid ingredient ID.", 0};
        }

        std::string errorMessage;
        if (!isValidIngredientInput(input, errorMessage))
        {
            return {false, errorMessage, id};
        }

        {
            std::scoped_lock lock(_store.mutex());
            Ingredient *existing = _store.ingredients.findMutable(id);
            if (existing == nullptr || !existing->active)
            {
                return {false, "Ingredient not found.", id};
            }

            if (input.supplierId > 0 && _store.suppliers.find(input.supplierId) == nullptr)
            {
                return {false, "Referenced supplier does not exist.", id};
            }
            existing->name = input.name;
            existing->description = input.description;
            existing->category = input.category;
            existing->freshness = input.freshness;
            existing->expiresAt = input.expiresAt;
            existing->cost = input.cost;
            existing->quantity = input.quantity;
            existing->minStock = input.minStock;
            existing->supplierId = input.supplierId;
            appendLog(EntityType::Ingredient, id, Action::Update, "Updated ingredient '" + input.name + "'");
        }

        if (!persist())
        {
            return {false, "Ingredient updated in memory, but saving to disk failed.", id};
        }

        return {true, "Ingredient updated.", id};
    }

    ServiceResult InventoryService::removeIngredient(int id)
    {
        if (id <= 0)
        {
            return {false, "Invalid ingredient ID.", 0};
        }

        std::string ingredientName;
        {
            std::scoped_lock lock(_store.mutex());
            Ingredient *existing = _store.ingredients.findMutable(id);
            if (existing == nullptr || !existing->active)
            {
                return {false, "Active ingredient not found.", id};
            }

            existing->active = false;
            ingredientName = existing->name;
            appendLog(EntityType::Ingredient, id, Action::Remove, "Archived Ingredient '" + ingredientName + "'");
        }

        if (!persist())
        {
            return {
                false, "Ingredient archived in memory, but saving to disk failed.", id};
        }

        return {true, "Ingredient removed.", id};
    }

    std::optional<Ingredient> InventoryService::findIngredientById(int id) const
    {
        std::scoped_lock lock(_store.mutex());
        const Ingredient *found = _store.ingredients.find(id);
        if (found == nullptr)
        {
            return std::nullopt;
        }
        return *found;
    }

    std::vector<Ingredient> InventoryService::searchIngredients(const IngredientFilter &filter) const
    {
        std::scoped_lock lock(_store.mutex());
        const std::string needle = toLowerCopy(filter.nameQuery);
        std::vector<Ingredient> matches;

        for (const auto &ing : _store.ingredients.all())
        {
            if (!filter.includeInactive && !ing.active)
            {
                continue;
            }
            if (filter.category && ing.category != *filter.category)
            {
                continue;
            }
            if (filter.freshness && ing.freshness != *filter.freshness)
            {
                continue;
            }
            if (filter.supplierId && ing.supplierId != *filter.supplierId)
            {
                continue;
            }
            if (!needle.empty())
            {
                const std::string hayName = toLowerCopy(ing.name);
                const std::string hayDesc = toLowerCopy(ing.description);
                if (hayName.find(needle) == std::string::npos && hayDesc.find(needle) == std::string::npos)
                {
                    continue;
                }
            }
            matches.push_back(ing);
        }
        return matches;
    }

    std::vector<Ingredient> InventoryService::sortIngredients(std::vector<Ingredient> items,
                                                              IngredientSortBy sortBy,
                                                              SortOrder order) const
    {
        if (sortBy == IngredientSortBy::None || items.size() <= 1)
        {
            return items;
        }

        const bool descending = (order == SortOrder::Descending);

        std::stable_sort(items.begin(), items.end(), [&](const Ingredient &a, const Ingredient &b)
                         {
            int cmp = 0;

            switch (sortBy)
            {
            case IngredientSortBy::None:
                return false;
            case IngredientSortBy::Id:
                if (a.id != b.id)
                    cmp = (a.id < b.id) ? -1 : 1;
                break;
            case IngredientSortBy::Name:
            {
                const std::string nameA = toLowerCopy(a.name);
                const std::string nameB = toLowerCopy(b.name);
                if (nameA != nameB)
                    cmp = (nameA < nameB) ? -1 : 1;
                break;
            }
            case IngredientSortBy::Quantity:
                if (a.quantity != b.quantity)
                    cmp = (a.quantity < b.quantity) ? -1 : 1;
                break;
            case IngredientSortBy::MinStock:
                if (a.minStock != b.minStock)
                    cmp = (a.minStock < b.minStock) ? -1 : 1;
                break;
            case IngredientSortBy::Cost:
                if (a.cost != b.cost)
                    cmp = (a.cost < b.cost) ? -1 : 1;
                break;
            }

            if (cmp == 0)
            {
                if (a.id == b.id)
                    return false;
                return descending ? (a.id > b.id) : (a.id < b.id);
            }

            return descending ? (cmp > 0) : (cmp < 0); });

        return items;
    }

    // Transactions
    ServiceResult InventoryService::recordTransaction(int ingredientId, TxType type, int supplierId, int amount, const ::std::string &note)
    {
        if (ingredientId <= 0)
        {
            return {false, "Invalid ingredient ID.", 0};
        }
        if (supplierId < 0)
        {
            return {false, "Supplier ID cannot be negative", 0};
        }
        if (amount == 0)
        {
            return {false, "Transaction amount cannot be zero.", 0};
        }
        if ((type == TxType::In || type == TxType::Out) && amount < 0)
        {
            return {false, "Amount must be positive for In and Out transactions.", 0};
        }

        int txId = 0;
        {
            std::scoped_lock lock(_store.mutex());
            Ingredient *existing = _store.ingredients.findMutable(ingredientId);
            if (existing == nullptr || !existing->active)
            {
                return {false, "Active ingredient not found.", 0};
            }
            if (supplierId > 0 && !_store.suppliers.find(supplierId))
            {
                return {false, "Referenced supplier does not exist.", 0};
            }

            int delta = 0;
            if (type == TxType::In)
            {
                delta = amount;
            }
            else if (type == TxType::Out)
            {
                delta = -amount;
            }
            else
            {
                delta = amount;
            }

            const long long nextQty = static_cast<long long>(existing->quantity) + delta;
            if (nextQty < 0)
            {
                return {false, "insufficient stock for requested operation.", 0};
            }

            existing->quantity = static_cast<int>(nextQty);

            Transaction tx{};
            tx.ingredientId = ingredientId;
            tx.type = type;
            tx.supplierId = supplierId;
            tx.amount = amount;
            tx.note = note;
            tx.timestamp = std::chrono::system_clock::now();
            txId = _store.transactions.add(std::move(tx));

            appendLog(EntityType::Transaction, txId, Action::Record, "Recorded " + std::string(toString(type)) + " (" + std::to_string(amount) + ") on ingredient #" + std::to_string(ingredientId));
        }

        if (!persist())
        {
            return {false, "Transaction recorded in memory, but saving to disk failed.", txId};
        }

        return {true, "Transaction recorded.", txId};
    }

    ServiceResult InventoryService::undoLastTransaction()
    {
        int undoneTxId = 0;
        {
            std::scoped_lock lock(_store.mutex());
            const auto &txs = _store.transactions.all();
            if (txs.empty())
            {
                return {false, "No transactions to undo.", 0};
            }

            const Transaction &lastTx = txs.back();
            undoneTxId = lastTx.id;
            Ingredient *ing = _store.ingredients.findMutable(lastTx.ingredientId);
            if (ing == nullptr)
            {
                return {false, "Target ingredient no longer exists.", undoneTxId};
            }

            int appliedDelta = 0;
            if (lastTx.type == TxType::In)
            {
                appliedDelta = lastTx.amount;
            }
            else if (lastTx.type == TxType::Out)
            {
                appliedDelta = -lastTx.amount;
            }
            else
            {
                appliedDelta = lastTx.amount;
            }

            const long long restoredQty = static_cast<long long>(ing->quantity) - appliedDelta;
            if (restoredQty < 0)
            {
                return {false, "Cannot undo transaction: resulting stock would be negative.", undoneTxId};
            }
            ing->quantity = static_cast<int>(restoredQty);
            _store.transactions.removeLast();

            appendLog(EntityType::Transaction, undoneTxId, Action::Undo, "Undid transaction #" + std::to_string(undoneTxId) + " on ingredient #" + std::to_string(lastTx.ingredientId));
        }

        if (!persist())
        {
            return {false, "Undo applied in memory, but saving to disk failed.", undoneTxId};
        }
        return {true, "Last transaction undone.", undoneTxId};
    }

    std::vector<Transaction> InventoryService::listTransactions() const
    {
        std::scoped_lock lock(_store.mutex());
        const auto &items = _store.transactions.all();
        return std::vector<Transaction>(items.begin(), items.end());
    }

    std::vector<Ingredient> InventoryService::getLowStockIngredients() const
    {
        std::scoped_lock lock(_store.mutex());
        std::vector<Ingredient> lowStock;
        for (const auto &ing : _store.ingredients.all())
        {
            if (ing.active && ing.quantity <= ing.minStock)
            {
                lowStock.push_back(ing);
            }
        }
        return lowStock;
    }

    std::vector<Ingredient> InventoryService::getExpiringSoon(int days) const
    {
        std::scoped_lock lock(_store.mutex());
        std::vector<Ingredient> expiring;
        if (days < 0)
        {
            return expiring;
        }

        const auto now = std::chrono::system_clock::now();
        const auto cutoff = now + std::chrono::hours(24 * days);

        for (const auto &ing : _store.ingredients.all())
        {
            if (ing.active && ing.expiresAt <= cutoff)
            {
                expiring.push_back(ing);
            }
        }
        return expiring;
    }

    InventoryStats InventoryService::getStats(int expiringSoonDays) const
    {
        std::scoped_lock lock(_store.mutex());
        InventoryStats stats{};
        stats.totalSuppliers = static_cast<int>(_store.suppliers.all().size());

        const auto now = std::chrono::system_clock::now();
        const auto cutoff = now + std::chrono::hours(std::max(0, expiringSoonDays) * 24);

        for (const auto &ing : _store.ingredients.all())
        {
            if (!ing.active)
            {
                continue;
            }
            ++stats.activeIngredients;
            if (ing.quantity <= ing.minStock)
            {
                ++stats.lowStockCount;
            }
            if (expiringSoonDays >= 0 && ing.expiresAt <= cutoff)
            {
                ++stats.expiringSoonCount;
            }
            stats.totalInventoryValue += ing.cost * static_cast<double>(ing.quantity);
        }
        return stats;
    }

    std::vector<LogEntry> InventoryService::listLogs() const
    {
        std::scoped_lock lock(_store.mutex());
        const auto &items = _store.logs.all();
        return std::vector<LogEntry>(items.begin(), items.end());
    }
}