#pragma once
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

namespace Color {
    const std::string RESET = "\033[0m";

    const std::string BLACK = "\033[30m";
    const std::string RED = "\033[31m";
    const std::string GREEN = "\033[32m";
    const std::string YELLOW = "\033[33m";
    const std::string BLUE = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN = "\033[36m";
    const std::string WHITE = "\033[37m";
    const std::string GRAY = "\033[90m";

    const std::string LIGHT_RED = "\033[91m";
    const std::string LIGHT_GREEN = "\033[92m";
    const std::string LIGHT_YELLOW = "\033[93m";
    const std::string LIGHT_BLUE = "\033[94m";
    const std::string LIGHT_MAGENTA = "\033[95m";
    const std::string LIGHT_CYAN = "\033[96m";
    const std::string LIGHT_WHITE = "\033[97m";

    enum Background {
        BG_BLACK = 0,
        BG_BLUE = 1,
        BG_GREEN = 2,
        BG_CYAN = 3,
        BG_RED = 4,
        BG_MAGENTA = 5,
        BG_YELLOW = 6,
        BG_WHITE = 7,
        BG_GRAY = 8
    };

    inline void setBackground(int bgCode) {
#ifdef _WIN32
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(hConsole, (bgCode << 4) | 7);
#endif
    }

    inline void resetBackground() {
#ifdef _WIN32
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(hConsole, 7);
#endif
    }
}
