#ifndef FILE_READER_H
#define FILE_READER_H

#include <ostream>
#include <string>

#include "structs.h"

// Loads the five CSV files from folder into an empty store.
// Returns false, after writing the reason to errors, if a file is missing,
// cannot be read or lacks a required column.
bool load_store(const std::string& folder, Store& store, std::ostream& errors);

#endif
