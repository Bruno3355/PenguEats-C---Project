#include <iostream>
#include "ui/ConsoleUI.hpp"

int main()
{
    std::cout << "And thus, the first step for a new Penguin restaurant happens!\n";
    penguEats::ConsoleUI ui;
    ui.run();
    return 0;
}