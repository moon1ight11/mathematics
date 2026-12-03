#pragma once

#include <string>
#include <vector>

// Численные методы поверх парсера выражений (переменные x, для 2D — x и y).
namespace num
{

    // "f(x) = g(x)" -> "(f(x)) - (g(x))"; выражение без '=' возвращается как есть.
    std::string toFunction(const std::string &equation);

    double evalAt(const std::string &expr, double x);

    // Производная в точке (центральная разность 4-го порядка).
    double derivative(const std::string &expr, double x);

    // Определённый интеграл (составная формула Симпсона).
    double integral(const std::string &expr, double a, double b);

    // Корни уравнения на [a, b]: смена знака + бисекция.
    std::vector<double> solve(const std::string &equation, double a, double b);

    // Объём под поверхностью z(x, y) по сетке z[j * nx + i] (метод трапеций).
    // Возвращает NaN, если данных нет или есть разрывы.
    double volume(const std::vector<double> &z, int nx, int ny, double dx, double dy);

} // namespace num
