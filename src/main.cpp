#include "modes/calculator.hpp"
#include "modes/sequences.hpp"
#include "utils/term.hpp"
#include <iostream>
#include <string>

int main()
{
    while (true)
    {
        term::clearScreen();
        term::title("Mathematics");

        std::cout << "\n";
        std::cout << "  " << term::color("1", term::YELLOW) << ") Калькулятор\n";
        std::cout << "  " << term::color("2", term::YELLOW) << ") Последовательности\n";
        std::cout << "  " << term::color("3", term::YELLOW) << ") Графики 2D       " << term::color("(скоро)", term::DIM) << "\n";
        std::cout << "  " << term::color("4", term::YELLOW) << ") Графики 3D       " << term::color("(скоро)", term::DIM) << "\n";
        std::cout << "  " << term::color("0", term::YELLOW) << ") Выход\n\n";
        std::cout << term::color("Выбор: ", term::CYAN);

        std::string choice;
        if (!std::getline(std::cin, choice))
            break;

        if (choice == "0" || choice == "exit" || choice == "quit")
            break;
        else if (choice == "1")
            runCalculator();
        else if (choice == "2")
            runSequences();
        // 3 и 4 — заглушки
    }

    term::clearScreen();
    std::cout << term::color("До встречи!\n", term::GREEN);
    return 0;
}