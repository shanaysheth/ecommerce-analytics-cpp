#ifndef MENU_H
#define MENU_H

#include <istream>
#include <ostream>

#include "structs.h"

void print_load_summary(const Store& store, std::ostream& out);

// Runs the menus until the user chooses to exit or the input ends.
void run_menu(const Store& store, std::istream& in, std::ostream& out);

#endif
