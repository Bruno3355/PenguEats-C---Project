#include <filesystem>
#include <iostream>

#include "data/DataStore.hpp"
#include "data/FileStorage.hpp"
#include "logic/InventoryService.hpp"
#include "ui/ConsoleUI.hpp"

int main()
{
    namespace fs = std::filesystem;
    const fs::path dataDir = "data";
    fs::create_directories(dataDir);
    const fs::path csvPath = dataDir / "inventory.csv";

    penguEats::DataStore store;
    penguEats::FileStorage storage(csvPath);

    std::vector<std::string> warnings;
    const bool loaded = storage.load(store, warnings);
    if (!loaded)
    {
        std::cerr << "Failed to load inventory.\n";
    }
    for (const auto &warning : warnings)
    {
        std::cerr << "Warning: " << warning << "\n";
    }

    penguEats::InventoryService service(store, storage);
    penguEats::ConsoleUI ui(service);
    ui.run();

    return 0;
}