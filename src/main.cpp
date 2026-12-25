// Usage: fecom [data-folder]   (default: the current folder)
#include <exception>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

#include "file_reader.h"
#include "menu.h"

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [data-folder]\n";
        return 2;
    }
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // city names contain non-ASCII letters
#endif
    try {
        Store store;
        if (!load_store(argc == 2 ? argv[1] : ".", store, std::cerr)) return 1;
        print_load_summary(store, std::cout);
        run_menu(store, std::cin, std::cout);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
