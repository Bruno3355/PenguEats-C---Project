#include <iostream>
#include <string>
#include "ui/ConsoleUI.hpp"

namespace penguEats
{
    namespace
    {
        // Use for printIngredients later?
    }
    void ConsoleUI::printMenu() const
    {
        std::cout << "\n== PenguEats Inventory === \n"
                     "1) Ingredients \n"
                     "2) Suppliers \n"
                     "3) Record transaction\n"
                     "4) Search / Sort \n"
                     "5) Reports \n"
                     "0) Save and exit \n";
    }

    void ConsoleUI::run()
    {
        std::string choice;
        while (true)
        {
            printMenu();
            std::cout << "> ";
            if (!std::getline(std::cin, choice))
                break;

            if (choice == "0")
            {
                std::cout << "\n Saving and exiting... \n\n";
                break;
            }
            else if (choice == "1")
            {
                std::cout << "\n You selected <List Ingredients>! \n"; // Add later listIngredients function
            }
            else if (choice == "2")
            {
                std::cout << "\n You selected < Suppliers >! \n"; // Add later suppliers function
            }
            else if (choice == "3")
            {
                std::cout << "\n You selected < Transactions >! \n"; // +Transactions functions
            }
            else if (choice == "4")
            {
                std::cout << "\n You selected < Search >! \n"; // +Search function
            }
            else if (choice == "5")
            {
                std::cout << "\n You selected < Reports >! \n"; // ++ Reports
            }
            else
            {
                std::cout << "\n Invalid option! \n";
            }
        }
    }
}