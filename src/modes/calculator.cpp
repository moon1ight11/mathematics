#include "calculator.hpp"
#include "../core/parser.hpp"
#include "../utils/term.hpp"
#include <iostream>
#include <string>
#include <cctype>

static bool splitAssignment(const std::string &line, std::string &name, std::string &expr)
{
    size_t eq = line.find('=');
    if (eq == std::string::npos)
        return false;

    std::string left = line.substr(0, eq);
    left.erase(0, left.find_first_not_of(" \t"));
    if (left.empty())
        return false;
    left.erase(left.find_last_not_of(" \t") + 1);

    for (char c : left)
        if (!std::isalnum((unsigned char)c) && c != '_')
            return false;
    if (!std::isalpha((unsigned char)left[0]) && left[0] != '_')
        return false;

    name = left;
    expr = line.substr(eq + 1);
    return true;
}

void runCalculator()
{
    term::clearScreen();
    term::title("Калькулятор", term::GREEN);
    std::cout << term::color("Операторы: + - * / ^  ( )      Постфикс: !  (факториал)\n", term::DIM);
    std::cout << term::color("Функции: sqrt sin cos tan abs log exp ln pow min max\n", term::DIM);
    std::cout << term::color("Присваивание: x = 5    |    'ans' — прошлый результат    |    'back' — выход\n\n", term::DIM);

    Parser p;
    std::string line;
    double last = 0;

    while (true)
    {
        std::cout << term::color("calc> ", term::CYAN);
        if (!std::getline(std::cin, line))
            break;
        if (line == "back" || line == "exit")
            break;
        if (line.empty())
            continue;

        try
        {
            std::string name, expr;
            if (splitAssignment(line, name, expr))
            {
                double v = p.evaluate(expr);
                p.variables[name] = v;
                last = v;
                std::cout << term::color("  " + name + " = " + std::to_string(v), term::GREEN) << "\n";
            }
            else
            {
                p.variables["ans"] = last;
                double v = p.evaluate(line);
                last = v;
                std::cout << term::color("  = " + std::to_string(v), term::GREEN) << "\n";
            }
        }
        catch (const std::exception &e)
        {
            std::cout << term::color(std::string("  Ошибка: ") + e.what(), term::RED) << "\n";
        }
    }
}