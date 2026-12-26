#include "menu.h"
#include "models.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    DWORD consoleMode = 0;
    const bool hasConsole = GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &consoleMode) != 0;
    const UINT originalCodePage = hasConsole ? GetConsoleOutputCP() : 0;
    const bool changedCodePage = originalCodePage != 0 && originalCodePage != CP_UTF8
                                 && SetConsoleOutputCP(CP_UTF8) != 0;
#endif

    school::Database db;
    school::runMenu(db, std::cin, std::cout);

#ifdef _WIN32
    if (changedCodePage) {
        std::cout.flush();
        SetConsoleOutputCP(originalCodePage);
    }
#endif
    return 0;
}
