#pragma once
#include <string>
#include "data/DataStore.hpp"
#include "data/FileStorage.hpp"

namespace penguEats
{

    struct ServiceResult
    {
        bool ok = false;
        std::string message;
        int id = 0;
    };

    struct IngredientInput
    // Update whenever a field is added/removed of the Ingredient entity
    {
        std::string name;
        std::string description;
        Category category = Category::Other;
        Freshness freshness = Freshness::Fresh;
        TimePoint expiresAt{};
        double cost = 0.0;
        int quantity = 0;
        int minStock = 0;
        int supplierId = 0;
    };

    struct IngredientFilter
    {
        std::string nameQuery;
        std::optional<Category> category;
        std::optional<Freshness> freshness;
        std::optional<int> supplierId;
        bool includeInactive = false;
    };

    enum class IngredientSortBy
    {
        None,
        Id,
        Name,
        Quantity,
        MinStock,
        Cost
    };
    enum class SortOrder
    {
        Ascending,
        Descending
    };

    struct InventoryStats
    {
        int activeIngredients = 0;
        int totalSuppliers = 0;
        int lowStockCount = 0;
        int expiringSoonCount = 0;
        double totalInventoryValue = 0.0;
    };

    class InventoryService
    {
    public:
        InventoryService(DataStore &store, const FileStorage &storage);

        ServiceResult createSupplier(const std::string &name, const std::string &contact);
        ServiceResult updateSupplier(int id, const std::string &name, const std::string &contact);
        ServiceResult removeSupplier(int id);
        std::vector<Supplier> listSuppliers() const;

        ServiceResult createIngredient(const IngredientInput &input);
        ServiceResult updateIngredient(int id, const IngredientInput &input);
        ServiceResult removeIngredient(int id); // Soft delete
        std::optional<Ingredient> findIngredientById(int id) const;
        std::vector<Ingredient> searchIngredients(const IngredientFilter &filter) const;
        std::vector<Ingredient> sortIngredients(
            std::vector<Ingredient> items,
            IngredientSortBy sortBy,
            SortOrder order = SortOrder::Ascending) const;

        ServiceResult recordTransaction(int ingredientId, TxType type, int supplierId, int amount, const std::string &note);
        ServiceResult undoLastTransaction();
        std::vector<Transaction> listTransactions() const;

        std::vector<Ingredient> getLowStockIngredients() const;
        std::vector<Ingredient> getExpiringSoon(int days) const;
        InventoryStats getStats(int expiringSoonDays = 7) const;
        std::vector<LogEntry> listLogs() const;

    private:
        DataStore &_store;
        const FileStorage &_storage;
        void appendLog(EntityType entityType, int entityId, Action action, const std::string &details);
        bool persist() const; // Helper for saving (prevent deadlock)
    };

}