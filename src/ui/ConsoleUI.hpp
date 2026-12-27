#pragma once
#include "logic/InventoryService.hpp"

namespace penguEats
{

    class ConsoleUI
    {
    public:
        explicit ConsoleUI(InventoryService &service);
        void run();

    private:
        InventoryService &_service;

        void printMenu() const;
        void handleSuppliers();
        void handleIngredients();
        void handleTransactions();
        void handleSearch();
        void handleReports();
        void handleLogs();
    };
}