#include "parser.hpp"
#include <iostream>
#include <string>
#include <cctype>

// Проверяет, является ли строка присваиванием "name = expr".
// Если да — возвращает true и заполняет name/expr.
static bool splitAssignment(const std::string& line, std::string& name, std::string& expr) {
    size_t eq = line.find('=');
    if (eq == std::string::npos) return false;

    // Слева должно быть только имя (буквы, цифры, _)
    std::string left = line.substr(0, eq);
    // Убираем пробелы
    left.erase(0, left.find_first_not_of(" \t"));
    left.erase(left.find_last_not_of(" \t") + 1);
    if (left.empty()) return false;
    for (char c : left) {
        if (!std::isalnum((unsigned char)c) && c != '_') return false;
    }
    if (!std::isalpha((unsigned char)left[0]) && left[0] != '_') return false;

    name = left;
    expr = line.substr(eq + 1);
    return true;
}

int main() {
    Parser p;
    std::string line;
    double lastResult = 0;

    std::cout << "Calculator (type 'exit' to quit)\n";
    std::cout << "Supports: + - * / ( ) and sqrt, sin, cos, tan, abs, log, exp\n";
    std::cout << "Assignment: x = 5   |   use 'ans' for last result\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;
        if (line == "exit" || line == "quit") break;
        if (line.empty()) continue;

        try {
            std::string name, expr;
            if (splitAssignment(line, name, expr)) {
                double value = p.evaluate(expr);
                p.variables[name] = value;
                lastResult = value;
                std::cout << name << " = " << value << "\n";
            } else {
                // Подставляем ans как переменную
                p.variables["ans"] = lastResult;
                double result = p.evaluate(line);
                lastResult = result;
                std::cout << result << "\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }
    return 0;
}