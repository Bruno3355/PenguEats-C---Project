#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <chrono>
#include <ctime>
#include <limits>
#include <optional>
#include "ui/ConsoleUI.hpp"

namespace penguEats
{
    namespace
    {
        void clearStdinLine()
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }

        std::optional<int> readInt(const std::string &prompt)
        {
            std::cout << prompt;
            int value = 0;
            if (!(std::cin >> value))
            {
                clearStdinLine();
                return std::nullopt;
            }
            clearStdinLine();
            return value;
        }

        std::optional<double> readDouble(const std::string &prompt)
        {
            std::cout << prompt;
            double value = 0.0;
            if (!(std::cin >> value))
            {
                clearStdinLine();
                return std::nullopt;
            }
            clearStdinLine();
            return value;
        }

        std::string formatTime(TimePoint tp)
        {
            const std::time_t tt = std::chrono::system_clock::to_time_t(tp);
            std::tm tm{};
#if defined(_WIN32)
            localtime_s(&tm, &tt);
#else
            localtime_r(&tt, &tm);
#endif
            std::ostringstream oss;
            oss << std::put_time(&tm, "%Y-%m-%d %H:%M");
            return oss.str();
        }

        void waitForReturnToMenu()
        {
            std::cout << "\n###############\n"
                      << "Press 'Enter' to return to main menu.\n"
                      << "###############\n";
            std::string dummy;
            std::getline(std::cin, dummy);
        }

        bool isCancelCommand(std::string_view input)
        {
            return input == "/Cancel" || input == "/cancel";
        }

        std::optional<std::string> readLineOrCancel(const std::string &prompt)
        {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line))
            {
                return std::nullopt;
            }
            if (isCancelCommand(line))
            {
                return std::nullopt;
            }
            return line;
        }
    }

    ConsoleUI::ConsoleUI(InventoryService &service) : _service(service) {}

    void ConsoleUI::printMenu() const
    {
        std::cout << "\n== PenguEats Inventory === \n"
                     "1) Ingredients \n"
                     "2) Suppliers \n"
                     "3) Record transaction\n"
                     "4) Search / Sort ingredients \n"
                     "5) Reports \n"
                     "6) Audit logs \n"
                     "0) Exit \n";
    }

    void ConsoleUI::run()
    {
        while (true)
        {
            printMenu();
            const auto choice = readInt("> ");
            if (!choice)
            {
                std::cout << "\nInvalid option!\n";
                waitForReturnToMenu();
                continue;
            }

            switch (*choice)
            {
            case 1:
                handleIngredients();
                waitForReturnToMenu();
                break;
            case 2:
                handleSuppliers();
                waitForReturnToMenu();
                break;
            case 3:
                handleTransactions();
                waitForReturnToMenu();
                break;
            case 4:
                handleSearch();
                waitForReturnToMenu();
                break;
            case 5:
                handleReports();
                waitForReturnToMenu();
                break;
            case 6:
                handleLogs();
                waitForReturnToMenu();
                break;
            case 0:
                std::cout << "\nExiting... \n\n";
                return;
            default:
                std::cout << "\nInvalid option!";
                waitForReturnToMenu();
                break;
            }
        }
    }

    void ConsoleUI::handleSuppliers()
    {
        std::cout << "\n[Suppliers]\n"
                  << "(1) List / (2) Create / (3) Update / (4) Remove / (0) Return to main menu\n\n";
        const auto op = readInt("> ");
        if (!op)
        {
            std::cout << "Cancelled. Returning to main menu.\n";
            return;
        }
        if (*op == 0)
        {
            std::cout << "Returning to main menu, \n";
            return;
        }

        if (*op == 1)
        {
            const auto suppliers = _service.listSuppliers();
            if (suppliers.empty())
            {
                std::cout << "No suppliers registred.\n";
                return;
            }
            for (const auto &s : suppliers)
            {
                std::cout << "#" << s.id << " | " << s.name << " | " << s.contact << "\n";
            }
        }

        else if (*op == 2)
        {
            const auto name = readLineOrCancel("Name (or type '/cancel' to cancel and return to main menu): ");
            if (!name)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto contact = readLineOrCancel("Contact (or type '/cancel' to cancel and return to main menu): ");
            if (!contact)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto res = _service.createSupplier(*name, *contact);
            std::cout << res.message << " (id=" << res.id << ")\n";
        }

        else if (*op == 3)
        {
            const auto id = readInt("ID (0 to cancel): ");
            if (!id || *id == 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto name = readLineOrCancel("Name (or type '/cancel' to cancel and return to main menu): ");
            if (!name)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto contact = readLineOrCancel("Contact (or type '/cancel' to cancel and return to main menu): ");
            if (!contact)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto res = _service.updateSupplier(*id, *name, *contact);
            std::cout << res.message << "\n";
        }

        else if (*op == 4)
        {
            const auto id = readInt("ID (0 to cancel): ");
            if (!id || *id == 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto res = _service.removeSupplier(*id);
            std::cout << res.message << "\n";
        }
        else
        {
            std::cout << "Unknown option.\n";
        }
    }

    void ConsoleUI::handleIngredients()
    {
        std::cout << "\n[Ingredients]\n"
                  << "(1) List active ingredients / (2) Create / (3) Remove (soft) / (0) Return to main menu\n\n";
        const auto op = readInt("> ");
        if (!op || *op == 0)
        {
            std::cout << "Cancelled. Returning to main menu.\n";
            return;
        }

        if (*op == 1)
        {
            IngredientFilter filter{};
            for (const auto &ing : _service.searchIngredients(filter))
            {
                std::cout << "#" << ing.id << " | " << ing.name
                          << " | qty=" << ing.quantity << " (min=" << ing.minStock << ")" << " | cost=" << ing.cost << " | exp=" << formatTime(ing.expiresAt) << "\n";
            }
        }
        else if (*op == 2)
        {
            IngredientInput input{};
            const auto name = readLineOrCancel("Name (or type '/cancel' to cancel and return to main menu): ");
            if (!name)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            input.name = *name;

            const auto desc = readLineOrCancel("Description (or type '/cancel' to cancel and return to main menu): ");
            if (!desc)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            input.description = *desc;

            const auto cost = readDouble("Unit cost (-1 to cancel): ");
            if (!cost || *cost < 0.0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            input.cost = *cost;

            const auto qty = readInt("Initial quantity (-1 to cancel): ");
            if (!qty || *qty < 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            input.quantity = *qty;

            const auto minStock = readInt("Min stock (-1 to cancel): ");
            if (!minStock || *minStock < 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            input.minStock = *minStock;

            const auto suppliers = _service.listSuppliers();
            if (!suppliers.empty())
            {
                std::cout << "\nSuppliers (0 for none, -1 to cancel):\n";
                for (std::size_t i = 0; i < suppliers.size(); ++i)
                {
                    std::cout << "  " << (i + 1) << ") #" << suppliers[i].id
                              << " | " << suppliers[i].name << "\n";
                }
                const auto supPick = readInt("Choice: ");
                if (!supPick || *supPick < -1 || static_cast<std::size_t>(*supPick) > suppliers.size())
                {
                    std::cout << "Cancelled or invalid choice. Returning to main menu.\n";
                    return;
                }
                if (*supPick == -1)
                {
                    std::cout << "Cancelled. Returning to main menu.\n";
                    return;
                }
                input.supplierId = (*supPick == 0)
                                       ? 0
                                       : suppliers[static_cast<std::size_t>(*supPick) - 1].id;
            }

            const auto days = readInt("Expires in N days (-1 to cancel): ");
            if (!days || *days < 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            input.expiresAt = std::chrono::system_clock::now() + std::chrono::hours(24 * (*days));

            const auto res = _service.createIngredient(input);
            std::cout << res.message << " (id=" << res.id << ")\n";
        }
        else if (*op == 3)
        {
            const auto id = readInt("Ingredient ID (0 to cancel): ");
            if (!id || *id == 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            const auto res = _service.removeIngredient(*id);
            std::cout << res.message << "\n";
        }
        else
        {
            std::cout << "Unknown option.\n";
        }
    }

    void ConsoleUI::handleTransactions()
    {
        std::cout << "\n[Transactions]\n"
                  << "(1) List  (2) In  (3) Out  (4) Adjust  (5) Undo last  (0) Back\n\n";
        const auto op = readInt("> ");
        if (!op || *op == 0)
        {
            std::cout << "Returning to main menu.\n";
            return;
        }

        if (*op == 1)
        {
            const auto transactions = _service.listTransactions();
            if (transactions.empty())
            {
                std::cout << "No transactions recorded.\n";
                return;
            }
            for (const auto &tx : transactions)
            {
                std::cout << "#" << tx.id << " | ing=#" << tx.ingredientId
                          << " | sup=#" << tx.supplierId
                          << " | " << toString(tx.type) << " " << tx.amount
                          << " | " << formatTime(tx.timestamp) << " | " << tx.note << "\n";
            }
        }
        else if (*op == 2 || *op == 3 || *op == 4)
        {
            IngredientFilter filter{};
            const auto ingredients = _service.searchIngredients(filter);
            if (ingredients.empty())
            {
                std::cout << "No active ingredients available. Create one first.\n";
                return;
            }

            std::cout << "\nSelect an ingredient:\n";
            for (std::size_t i = 0; i < ingredients.size(); ++i)
            {
                const auto &ing = ingredients[i];
                std::cout << "  " << (i + 1) << ") #" << ing.id << " | " << ing.name
                          << " | qty=" << ing.quantity << " (min=" << ing.minStock << ")"
                          << " | sup=#" << ing.supplierId << "\n";
            }

            const auto ingPick = readInt("Choice (0 to cancel): ");
            if (!ingPick || *ingPick == 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }
            if (*ingPick < 1 || static_cast<std::size_t>(*ingPick) > ingredients.size())
            {
                std::cout << "Choice out of range. Returning to main menu.\n";
                return;
            }

            const auto &selectedIng = ingredients[static_cast<std::size_t>(*ingPick) - 1];
            const int ingId = selectedIng.id;

            int supId = 0;
            const auto suppliers = _service.listSuppliers();
            if (!suppliers.empty())
            {
                std::cout << "\nSelect a supplier (0 for none, -1 to cancel, hint: #"
                          << selectedIng.supplierId << "):\n";
                for (std::size_t i = 0; i < suppliers.size(); ++i)
                {
                    const auto &sup = suppliers[i];
                    std::cout << "  " << (i + 1) << ") #" << sup.id << " | " << sup.name
                              << " | " << sup.contact << "\n";
                }

                const auto supPick = readInt("Choice: ");
                if (!supPick || *supPick == -1)
                {
                    std::cout << "Cancelled. Returning to main menu.\n";
                    return;
                }
                if (*supPick < 0 || static_cast<std::size_t>(*supPick) > suppliers.size())
                {
                    std::cout << "Supplier choice out of range. Returning to main menu.\n";
                    return;
                }
                if (*supPick > 0)
                {
                    supId = suppliers[static_cast<std::size_t>(*supPick) - 1].id;
                }
            }

            const auto amt = readInt("Amount (0 to cancel, signed for Adjust): ");
            if (!amt || *amt == 0)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }

            const auto note = readLineOrCancel("Note (or type '/cancel' to cancel and return to main menu): ");
            if (!note)
            {
                std::cout << "Cancelled. Returning to main menu.\n";
                return;
            }

            TxType type = TxType::In;
            if (*op == 3)
            {
                type = TxType::Out;
            }
            else if (*op == 4)
            {
                type = TxType::Adjust;
            }

            const auto res = _service.recordTransaction(ingId, type, supId, *amt, *note);
            std::cout << res.message << "\n";
        }
        else if (*op == 5)
        {
            const auto res = _service.undoLastTransaction();
            std::cout << res.message << "\n";
        }
        else
        {
            std::cout << "Unknown option.\n";
        }
    }

    void ConsoleUI::handleSearch()
    {
        IngredientFilter filter{};
        const auto query = readLineOrCancel("Name/description query (blank for any, '/cancel' to abort): ");
        if (!query)
        {
            std::cout << "Cancelled. Returning to main menu.\n";
            return;
        }
        filter.nameQuery = *query;

        auto results = _service.searchIngredients(filter);
        if (results.empty())
        {
            std::cout << "No matching ingredients found.\n";
            return;
        }

        auto printResults = [](const std::vector<Ingredient> &items)
        {
            std::cout << "\n###############\n";
            for (const auto &ing : items)
            {
                std::cout << "#" << ing.id << " | " << ing.name
                          << " | qty=" << ing.quantity << " (min=" << ing.minStock << ")"
                          << " | cost=" << ing.cost << "\n";
            }
            std::cout << "\n###############\n";
        };

        printResults(results);

        while (true)
        {
            std::cout << "\n # Sort results by:\n"
                      << "  (1) ID  / "
                      << "  (2) Name  / "
                      << "  (3) Quantity  / "
                      << "  (4) Min stock  / "
                      << "  (5) Cost  / "
                      << "  (0) Exit\n";

            const auto choice = readInt("> ");
            if (!choice || *choice == 0)
            {
                break;
            }

            IngredientSortBy sortBy = IngredientSortBy::None;
            switch (*choice)
            {
            case 1:
                sortBy = IngredientSortBy::Id;
                break;
            case 2:
                sortBy = IngredientSortBy::Name;
                break;
            case 3:
                sortBy = IngredientSortBy::Quantity;
                break;
            case 4:
                sortBy = IngredientSortBy::MinStock;
                break;
            case 5:
                sortBy = IngredientSortBy::Cost;
                break;
            default:
                std::cout << "Invalid sort option. Please choose 0-5.\n";
                continue;
            }

            const auto dirInput = readLineOrCancel("Order [A]scending / [D]escending (default A, '/cancel' to done): ");
            if (!dirInput)
            {
                break;
            }

            SortOrder order = SortOrder::Ascending;
            if (!dirInput->empty() && ((*dirInput)[0] == 'd' || (*dirInput)[0] == 'D'))
            {
                order = SortOrder::Descending;
            }

            results = _service.sortIngredients(std::move(results), sortBy, order);
            std::cout << "\nSorted results:\n";
            printResults(results);
        }
    }

    void ConsoleUI::handleReports()
    {
        const auto stats = _service.getStats(7);
        std::cout << "\n[Stats] active=" << stats.activeIngredients
                  << " | suppliers=" << stats.totalSuppliers
                  << " | lowStock=" << stats.lowStockCount
                  << " | expiring<=7d=" << stats.expiringSoonCount
                  << " | value=" << stats.totalInventoryValue << "\n";

        std::cout << "[Low Stock]\n";
        for (const auto &ing : _service.getLowStockIngredients())
        {
            std::cout << "  #" << ing.id << " " << ing.name
                      << " (" << ing.quantity << "/" << ing.minStock << ")\n";
        }
    }

    void ConsoleUI::handleLogs()
    {
        const auto logs = _service.listLogs();
        if (logs.empty())
        {
            std::cout << "No audit logs recorded.\n";
            return;
        }

        std::cout << "\n[Audit Logs] Total: " << logs.size() << "\n"
                  << "Show last N entries (0 for all, -1 to cancel): ";
        const auto nOpt = readInt("");
        if (!nOpt)
        {
            std::cout << "Invalid count.\n";
            return;
        }
        if (*nOpt < 0)
        {
            std::cout << "Cancelled. Returning to main menu.\n";
            return;
        }

        const std::size_t total = logs.size();
        const std::size_t count = (*nOpt == 0)
                                      ? total
                                      : std::min(total, static_cast<std::size_t>(*nOpt));
        const std::size_t start = total - count;

        constexpr std::size_t pageSize = 20;
        for (std::size_t i = start; i < total; ++i)
        {
            const auto &log = logs[i];
            std::cout << formatTime(log.timestamp) << " | "
                      << toString(log.entityType) << " #" << log.entityId
                      << " | " << toString(log.action) << " | " << log.details << "\n";

            const std::size_t printed = i - start + 1;
            if (printed % pageSize == 0 && i + 1 < total)
            {
                const auto cmd = readLineOrCancel("Press Enter for more (/cancel to quit): ");
                if (!cmd)
                {
                    std::cout << "Cancelled. Returning to main menu.\n";
                    break;
                }
            }
        }
    }
}