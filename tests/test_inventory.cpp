#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "data/DataStore.hpp"
#include "data/FileStorage.hpp"
#include "logic/InventoryService.hpp"

namespace fs = std::filesystem;

namespace
{
    struct TempCsvEnv
    {
        fs::path dir;
        fs::path csvPath;
        penguEats::DataStore store;
        penguEats::FileStorage storage;
        penguEats::InventoryService service;

        explicit TempCsvEnv(const std::string &tag)
            : dir(fs::temp_directory_path() / ("pengueats_test_" + tag)),
              csvPath(dir / "inventory.csv"),
              storage(csvPath),
              service(store, storage)
        {
            std::error_code ec;
            fs::remove_all(dir, ec);
            fs::create_directories(dir);
        }

        ~TempCsvEnv()
        {
            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    };

    penguEats::IngredientInput makeSampleIngredient(const std::string &name,
                                                    int quantity = 10,
                                                    int minStock = 3,
                                                    double cost = 24.50,
                                                    int supplierId = 0,
                                                    int expiresInDays = 3)
    {
        penguEats::IngredientInput input{};
        input.name = name;
        input.description = "Fresh salmon";
        input.category = penguEats::Category::Other;
        input.freshness = penguEats::Freshness::Fresh;
        input.expiresAt = std::chrono::system_clock::now() + std::chrono::hours(24 * expiresInDays);
        input.cost = cost;
        input.quantity = quantity;
        input.minStock = minStock;
        input.supplierId = supplierId;
        return input;
    }
} // namespace

TEST_CASE("Cannot remove supplier referenced by an active ingredient", "[suppliers]")
{
    TempCsvEnv env("supplier_remove_block");

    const auto sup = env.service.createSupplier("Easy Fish", "cheap@easyfish.test");
    REQUIRE(sup.ok);

    const auto ing = env.service.createIngredient(
        makeSampleIngredient("Big Salmon", 10, 3, 28.50, sup.id, 4));
    REQUIRE(ing.ok);

    // Removal must fail while an active ingredient still references the supplier.
    const auto blocked = env.service.removeSupplier(sup.id);
    REQUIRE_FALSE(blocked.ok);

    // Soft-deleting the ingredient will free the supplier for removal.
    REQUIRE(env.service.removeIngredient(ing.id).ok);
    REQUIRE(env.service.removeSupplier(sup.id).ok);
}

TEST_CASE("Empty name must be rejected by Supplier validation", "[suppliers]")
{
    TempCsvEnv env("supplier_validation");

    const auto bad = env.service.createSupplier("", "contact@example.test");
    REQUIRE_FALSE(bad.ok);
}

TEST_CASE("Soft-deleted ingredients must not appear in search", "[ingredients]")
{
    TempCsvEnv env("ingredient_soft_delete");

    const auto created = env.service.createIngredient(makeSampleIngredient("Atlantic Salmon", 8, 2, 65.00));
    REQUIRE(created.ok);

    penguEats::IngredientFilter activeFilter{};
    REQUIRE(env.service.searchIngredients(activeFilter).size() == 1);

    REQUIRE(env.service.removeIngredient(created.id).ok);

    REQUIRE(env.service.searchIngredients(activeFilter).empty());

    const auto stored = env.service.findIngredientById(created.id);
    REQUIRE(stored.has_value());
    REQUIRE_FALSE(stored->active);
}

TEST_CASE("Ingredient validation must reject negative cost and quantity", "[ingredients]")
{
    TempCsvEnv env("ingredient_validation");

    auto negativeCost = makeSampleIngredient("Sea Bass");
    negativeCost.cost = -5.0;
    REQUIRE_FALSE(env.service.createIngredient(negativeCost).ok);

    auto negativeQty = makeSampleIngredient("Sea Bass");
    negativeQty.quantity = -1;
    REQUIRE_FALSE(env.service.createIngredient(negativeQty).ok);
}

TEST_CASE("Transactions enforce stock limits and allow undo", "[transactions]")
{
    TempCsvEnv env("transactions_undo");

    const auto created = env.service.createIngredient(makeSampleIngredient("King Prawns", 5, 2, 49.90));
    REQUIRE(created.ok);

    // Outgoing transaction exceeding available stock must fail.
    const auto overdraw = env.service.recordTransaction(
        created.id, penguEats::TxType::Out, 0, 10, "Excess order");
    REQUIRE_FALSE(overdraw.ok);

    // Valid outgoing transaction updates stock.
    const auto outTx = env.service.recordTransaction(
        created.id, penguEats::TxType::Out, 0, 3, "Dinner service");
    REQUIRE(outTx.ok);
    REQUIRE(env.service.findIngredientById(created.id)->quantity == 2);

    // Undo restores previous stock level.
    const auto undo = env.service.undoLastTransaction();
    REQUIRE(undo.ok);
    REQUIRE(env.service.findIngredientById(created.id)->quantity == 5);
}

TEST_CASE("Reports detect low stock and display combined stats", "[reports]")
{
    TempCsvEnv env("reports_stats");

    const auto sup = env.service.createSupplier("Coastal", "sales@coastal.test");
    REQUIRE(sup.ok);

    // Low stock: quantity (2) <= minStock (5)
    REQUIRE(env.service.createIngredient(
                           makeSampleIngredient("Big Fish", 2, 5, 10.00, sup.id, 3))
                .ok);

    // Healthy stock: quantity (10) > minStock (2)
    REQUIRE(env.service.createIngredient(
                           makeSampleIngredient("Small Fish", 10, 2, 20.00, sup.id, 14))
                .ok);

    const auto lowStock = env.service.getLowStockIngredients();
    REQUIRE(lowStock.size() == 1);
    REQUIRE(lowStock.front().name == "Big Fish");

    const auto stats = env.service.getStats(7);
    REQUIRE(stats.activeIngredients == 2);
    REQUIRE(stats.totalSuppliers == 1);
    REQUIRE(stats.lowStockCount == 1);
    REQUIRE(stats.expiringSoonCount == 1);
}

TEST_CASE("CSV persistence round-trips special characters without any warnings", "[persistence]")
{
    TempCsvEnv env("csv_roundtrip");

    const auto sup = env.service.createSupplier("Bay; Fishes", "info@bayfish.test");
    REQUIRE(sup.ok);

    auto input = makeSampleIngredient("Shrimp; Shy", 8, 4, 49.90, sup.id, 5);
    input.description = "Grade \"A\" catch";
    const auto ing = env.service.createIngredient(input);
    REQUIRE(ing.ok);

    penguEats::DataStore reloadedStore;
    penguEats::FileStorage reloadedStorage(env.csvPath);
    std::vector<std::string> warnings;

    REQUIRE(reloadedStorage.load(reloadedStore, warnings));
    REQUIRE(warnings.empty());
    REQUIRE(reloadedStore.suppliers.all().size() == 1);
    REQUIRE(reloadedStore.suppliers.all().front().name == "Bay; Fishes");

    const auto loadedIng = reloadedStore.ingredients.find(ing.id);
    REQUIRE(loadedIng != nullptr);
    REQUIRE(loadedIng->active);
    REQUIRE(loadedIng->name == "Shrimp; Shy");
    REQUIRE(loadedIng->description == "Grade \"A\" catch");
    REQUIRE(loadedIng->quantity == 8);
}