// Leak check: replaces operator new and delete with counting versions, then
// loads a data folder, visits every menu and confirms that every allocation
// made along the way was freed. The program allocates only through new.
#include <cstdlib>
#include <iostream>
#include <new>
#include <sstream>
#include <string>

#include "file_reader.h"
#include "menu.h"

static long long live = 0;
static long long total = 0;

void* operator new(std::size_t size) {
    void* memory = std::malloc(size ? size : 1);
    if (!memory) throw std::bad_alloc();
    live++;
    total++;
    return memory;
}
void* operator new[](std::size_t size) { return operator new(size); }
void operator delete(void* memory) noexcept {
    if (!memory) return;
    live--;
    std::free(memory);
}
void operator delete[](void* memory) noexcept { operator delete(memory); }
void operator delete(void* memory, std::size_t) noexcept { operator delete(memory); }
void operator delete[](void* memory, std::size_t) noexcept { operator delete(memory); }

static void session(const std::string& folder) {
    Store store;
    if (!load_store(folder, store, std::cerr)) std::exit(1);
    std::string id = store.customers.empty() ? "none" : store.customers[0].id;
    std::istringstream in("1\n" + id + "\n1\nunknown\n2\n1\n2\n3\n4\n5\n3\n1\n2\n3\n4\n5\n6\n");
    std::ostringstream out;
    print_load_summary(store, out);
    run_menu(store, in, out);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: memory_check data-folder\n";
        return 2;
    }
    const std::string folder = argv[1];
    { std::ostringstream warm_up; warm_up << 1.5 << 1; }  // one-off library allocations

    long long before = live;
    session(folder);
    long long left = live - before;

    // Control: a deliberate leak must be noticed, or the counter is not working.
    int* volatile leak = new int(0);
    bool counter_works = live - before == left + 1;
    delete leak;

    std::cout << total << " allocations, " << left << " not freed\n";
    return (left == 0 && counter_works) ? 0 : 1;
}
