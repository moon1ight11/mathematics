#include "parser.hpp"
#include <cctype>
#include <cmath>
#include <algorithm>
#include <sstream>

void Parser::skipSpaces()
{
    while (pos < src->size() && std::isspace((*src)[pos]))
        ++pos;
}

char Parser::peek()
{
    skipSpaces();
    if (pos >= src->size())
        return '\0';
    return (*src)[pos];
}

char Parser::get()
{
    skipSpaces();
    if (pos >= src->size())
        return '\0';
    return (*src)[pos++];
}

double Parser::evaluate(const std::string &expr)
{
    src = &expr;
    pos = 0;
    double result = parseExpression();
    skipSpaces();
    if (pos != src->size())
    {
        throw std::runtime_error("Unexpected character: '" + std::string(1, (*src)[pos]) + "'");
    }
    return result;
}

double Parser::parseExpression()
{
    double left = parseTerm();
    while (true)
    {
        char op = peek();
        if (op == '+')
        {
            get();
            left += parseTerm();
        }
        else if (op == '-')
        {
            get();
            left -= parseTerm();
        }
        else
            break;
    }
    return left;
}

double Parser::parseTerm()
{
    double left = parsePower();
    while (true)
    {
        char op = peek();
        if (op == '*')
        {
            get();
            left *= parsePower();
        }
        else if (op == '/')
        {
            get();
            double right = parsePower();
            if (right == 0)
                throw std::runtime_error("Division by zero");
            left /= right;
        }
        else
            break;
    }
    return left;
}

double Parser::parsePower()
{
    double base = parseFactor();

    while (peek() == '!')
    {
        get();
        if (base < 0 || base != std::floor(base))
            throw std::runtime_error("Factorial requires non-negative integer");
        if (base > 170)
            throw std::runtime_error("Factorial too large (max 170!)");
        double result = 1;
        for (int i = 2; i <= (int)base; ++i)
            result *= i;
        base = result;
    }

    if (peek() == '^')
    {
        get();
        double exponent = parsePower();
        return std::pow(base, exponent);
    }
    return base;
}

double Parser::parseFactor()
{
    char c = peek();

    if (c == '-')
    {
        get();
        return -parseFactor();
    }
    if (c == '+')
    {
        get();
        return parseFactor();
    }

    if (c == '(')
    {
        get();
        double val = parseExpression();
        if (get() != ')')
            throw std::runtime_error("Expected ')'");
        return val;
    }

    if (std::isdigit(c) || c == '.')
    {
        return parseNumber();
    }

    if (std::isalpha(c) || c == '_')
    {
        std::string name = parseIdentifier();
        if (peek() == '(')
        {
            return parseFunction(name);
        }
        if (name == "pi")
            return 3.14159265358979323846;
        if (name == "e")
            return 2.71828182845904523536;
        auto it = variables.find(name);
        if (it == variables.end())
            throw std::runtime_error("Unknown variable: " + name);
        return it->second;
    }

    throw std::runtime_error(std::string("Unexpected character: '") + c + "'");
}

double Parser::parseNumber()
{
    size_t start = pos;
    bool dotSeen = false;
    while (pos < src->size())
    {
        char c = (*src)[pos];
        if (std::isdigit(c))
        {
            ++pos;
        }
        else if (c == '.' && !dotSeen)
        {
            dotSeen = true;
            ++pos;
        }
        else
            break;
    }
    return std::stod(src->substr(start, pos - start));
}

std::string Parser::parseIdentifier()
{
    size_t start = pos;
    while (pos < src->size() &&
           (std::isalnum((unsigned char)(*src)[pos]) || (*src)[pos] == '_'))
        ++pos;
    return src->substr(start, pos - start);
}

double Parser::parseFunction(const std::string &name)
{
    get();
    double arg1 = parseExpression();

    double arg2 = 0;
    bool hasArg2 = false;
    if (peek() == ',')
    {
        get();
        arg2 = parseExpression();
        hasArg2 = true;
    }
    if (get() != ')')
        throw std::runtime_error("Expected ')' after " + name);

    if (name == "sqrt")
        return std::sqrt(arg1);
    if (name == "sin")
        return std::sin(arg1);
    if (name == "cos")
        return std::cos(arg1);
    if (name == "tan")
        return std::tan(arg1);
    if (name == "abs")
        return std::fabs(arg1);
    if (name == "exp")
        return std::exp(arg1);
    if (name == "ln")
        return std::log(arg1);

    if (name == "pow")
    {
        if (!hasArg2)
            throw std::runtime_error("pow requires 2 arguments");
        return std::pow(arg1, arg2);
    }
    if (name == "min")
    {
        if (!hasArg2)
            throw std::runtime_error("min requires 2 arguments");
        return std::min(arg1, arg2);
    }
    if (name == "max")
    {
        if (!hasArg2)
            throw std::runtime_error("max requires 2 arguments");
        return std::max(arg1, arg2);
    }
    if (name == "log")
    {
        if (hasArg2)
            return std::log(arg1) / std::log(arg2);
        return std::log(arg1);
    }

    throw std::runtime_error("Unknown function: " + name);
}
