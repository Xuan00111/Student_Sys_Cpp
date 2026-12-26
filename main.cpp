#include "menu.h"
#include "models.h"
#include "storage.h"

#include <filesystem>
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
    const std::filesystem::path dataDirectory{"."};
    int exitCode = 1;
    if (school::loadAll(db, dataDirectory, std::cout)) {
        school::runMenu(db, dataDirectory, std::cin, std::cout);
        if (school::saveAll(db, dataDirectory, std::cout)) {
            std::cout << "退出时已自动保存。\n";
            exitCode = 0;
        } else {
            std::cout << "退出时自动保存失败。\n";
        }
    } else {
        std::cout << "启动加载失败，程序已退出。\n";
    }

#ifdef _WIN32
    if (changedCodePage) {
        std::cout.flush();
        SetConsoleOutputCP(originalCodePage);
    }
#endif
    return exitCode;
}
