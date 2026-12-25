// Reader for delimited text with quoted fields.
#ifndef CSV_H
#define CSV_H

#include <cstddef>
#include <istream>
#include <string>

#include "containers/dynamic_array.h"

class CsvReader {
public:
    CsvReader(std::istream& in, char delimiter) : in_(in), delimiter_(delimiter) {}

    // Reads the next record into fields. Returns false at the end of input.
    // Blank lines are skipped. error is set for a record with broken quoting.
    bool next(DynamicArray<std::string>& fields, const char*& error);

    // Line on which the last record started, counting from 1.
    std::size_t line() const { return record_line_; }

private:
    std::istream& in_;
    char delimiter_;
    std::size_t current_line_ = 1;
    std::size_t record_line_ = 0;
};

// Picks ';' or ',' from the header line, then rewinds the stream.
char detect_delimiter(std::istream& in);

#endif
