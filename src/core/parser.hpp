#pragma once

#include <string>
#include <map>
#include <stdexcept>

class Parser
{
public:
    double evaluate(const std::string &expr);

    std::map<std::string, double> variables;

private:
    const std::string *src = nullptr;
    size_t pos = 0;

    void skipSpaces();
    char peek();
    char get();

    double parseExpression();
    double parseTerm();
    double parseFactor();
    double parsePower();

    double parseNumber();
    std::string parseIdentifier();
    double parseFunction(const std::string &name);
};
