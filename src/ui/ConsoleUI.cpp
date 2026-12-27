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

        std::string readLine(const std::string &prompt)
        {
            std::cout << prompt;
            std::string line;
            std::getline(std::cin, line);
            return line;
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
    }

    ConsoleUI::ConsoleUI(InventoryService &service) : _service(service) {}

    void ConsoleUI::printMenu() const
    {
        std::cout << "\n== PenguEats Inventory === \n"
                     "1) Ingredients \n"
                     "2) Suppliers \n"
                     "3) Record transaction\n"
                     "4) Search / Sort \n"
                     "5) Reports \n"
                     "6) Audit logs \n"
                     "0) Exit \n";
    }

    void ConsoleUI::run()
    {
        std::string choice;
        while (true)
        {
            printMenu();
            const auto choice = readInt("> ");
            if (!choice)
            {
                std::cout << "\nInvalid option!\n";
                continue;
            }

            switch (*choice)
            {
            case 1:
                handleIngredients();
                break;
            case 2:
                handleSuppliers();
                break;
            case 3:
                handleTransactions();
                break;
            case 4:
                handleSearch();
                break;
            case 5:
                handleReports();
                break;
            case 6:
                handleLogs();
                break;
            case 0:
                std::cout << "\nExiting... \n\n";
                return;
            default:
                std::cout << "\nInvalid option!";
                break;
            }
        }
    }

    void ConsoleUI::handleSuppliers()
    {
        std::cout << "\n[Suppliers]\n"
                  << "1) List 2) Create 3) Update 4) Remove\n";
        const auto op = readInt("> ");
        if (!op)
        {
            std::cout << "Invalid input.\n";
            return;
        }

        if (*op == 1)
        {
            for (const auto &s : _service.listSuppliers())
            {
                std::cout << "#" << s.id << " | " << s.name << " | " << s.contact << "\n";
            }
        }
        else if (*op == 2)
        {
            const std::string name = readLine("Name: ");
            const std::string contact = readLine("Contact: ");
            const auto res = _service.createSupplier(name, contact);
            std::cout << res.message << " (id=" << res.id << ")\n";
        }
        else if (*op == 3)
        {
            const auto id = readInt("ID: ");
            if (!id)
            {
                std::cout << "Invalid ID.\n";
                return;
            }
            const std::string name = readLine("New name: ");
            const std::string contact = readLine("New contact: ");
            const auto res = _service.updateSupplier(*id, name, contact);
            std::cout << res.message << "\n";
        }
        else if (*op == 4)
        {
            const auto id = readInt("ID: ");
            if (!id)
            {
                std::cout << "Invalid ID.\n";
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
                  << "1) List active 2) Create 3) Remove (soft)\n";
        const auto op = readInt("> ");
        if (!op)
        {
            std::cout << "Invalid input.\n";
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
            input.name = readLine("Name: ");
            input.description = readLine("Description: ");
            const auto cost = readDouble("Unit cost: ");
            const auto qty = readInt("Initial quantity: ");
            const auto minStock = readInt("Min stock: ");
            const auto supplierId = readInt("Supplier ID (0 for none): ");
            const auto days = readInt("Expires in N days: ");
            if (!cost || !qty || !minStock || !supplierId || !days)
            {
                std::cout << "Invalid numeric input.\n";
                return;
            }
            input.cost = *cost;
            input.quantity = *qty;
            input.minStock = *minStock;
            input.supplierId = *supplierId;
            input.expiresAt = std::chrono::system_clock::now() + std::chrono::hours(24 * (*days));

            const auto res = _service.createIngredient(input);
            std::cout << res.message << " (id=" << res.id << ")\n";
        }
        else if (*op == 3)
        {
            const auto id = readInt("Ingredient ID: ");
            if (!id)
            {
                std::cout << "invalid ID.\n";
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
                  << "1) List  2) In  3) Out  4) Adjust  5) Undo last\n";
        const auto op = readInt("> ");
        if (!op)
        {
            std::cout << "Invalid input.\n";
            return;
        }

        if (*op == 1)
        {
            for (const auto &tx : _service.listTransactions())
            {
                std::cout << "#" << tx.id << " | ing=#" << tx.ingredientId
                          << " | " << toString(tx.type) << " " << tx.amount
                          << " | " << formatTime(tx.timestamp) << " | " << tx.note << "\n";
            }
        }
        else if (*op == 2 || *op == 3 || *op == 4)
        {
            const auto ingId = readInt("Ingredient ID: ");
            const auto supId = readInt("Supplier ID (0 if none): ");
            const auto amt = readInt("Amount (signed for Adjust): ");
            if (!ingId || !supId || !amt)
            {
                std::cout << "Invalid numeric input.\n";
                return;
            }
            const std::string note = readLine("Note: ");

            TxType type = TxType::In;
            if (*op == 3)
                type = TxType::Out;
            else if (*op == 4)
                type = TxType::Adjust;

            const auto res = _service.recordTransaction(*ingId, type, *supId, *amt, note);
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
        filter.nameQuery = readLine("Name/description query (blank for any): ");
        const auto results = _service.searchIngredients(filter);
        for (const auto &ing : results)
        {
            std::cout << "#" << ing.id << " | " << ing.name
                      << " | qty=" << ing.quantity << " (min=" << ing.minStock << ")"
                      << " | cost=" << ing.cost << "\n";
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
        for (const auto &log : _service.listLogs())
        {
            std::cout << formatTime(log.timestamp) << " | "
                      << toString(log.entityType) << " #" << log.entityId
                      << " | " << toString(log.action) << " | " << log.details << "\n";
        }
    }
}