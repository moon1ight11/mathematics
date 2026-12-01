#pragma once
#include <string>
#include <iostream>

namespace term
{

    // ANSI-цвета
    inline const char *RESET = "\033[0m";
    inline const char *BOLD = "\033[1m";
    inline const char *DIM = "\033[2m";
    inline const char *RED = "\033[31m";
    inline const char *GREEN = "\033[32m";
    inline const char *YELLOW = "\033[33m";
    inline const char *BLUE = "\033[34m";
    inline const char *MAGENTA = "\033[35m";
    inline const char *CYAN = "\033[36m";
    inline const char *WHITE = "\033[37m";

    inline std::string color(const std::string &t, const char *code)
    {
        return std::string(code) + t + RESET;
    }

    inline void clearScreen()
    {
        std::cout << "\033[2J\033[H";
    }

    inline void title(const std::string &text, const char *code = CYAN)
    {
        const int width = 60;
        std::cout << color(std::string(width, '='), code) << "\n";
        int pad = (width - (int)text.size()) / 2;
        if (pad < 0)
            pad = 0;
        std::cout << color(std::string(pad, ' ') + text, code) << "\n";
        std::cout << color(std::string(width, '='), code) << "\n";
    }

    inline void hr(char c = '-', int width = 60)
    {
        std::cout << std::string(width, c) << "\n";
    }

} // namespace term