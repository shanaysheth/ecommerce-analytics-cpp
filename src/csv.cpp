#include "csv.h"

#include <utility>

bool CsvReader::next(DynamicArray<std::string>& fields, const char*& error) {
    const int eof = std::char_traits<char>::eof();
    std::streambuf* buffer = in_.rdbuf();

    // Skip a UTF-8 byte order mark at the start of the file.
    if (record_line_ == 0 && buffer->sgetc() == 0xEF) {
        buffer->sbumpc();
        if (buffer->sgetc() == 0xBB) {
            buffer->sbumpc();
            buffer->sbumpc();
        } else {
            buffer->sungetc();
        }
    }

    // Skip blank lines.
    int c = buffer->sgetc();
    while (c == '\n' || c == '\r') {
        if (c == '\n') current_line_++;
        c = buffer->snextc();
    }
    if (c == eof) return false;

    fields.clear();
    error = nullptr;
    record_line_ = current_line_;

    std::string field;
    bool quoted = false;       // inside an opening quote
    bool closed_quote = false; // the current field was quoted and has ended

    while (true) {
        c = buffer->sbumpc();
        if (quoted) {
            if (c == eof) {
                error = "quote is never closed";
                break;
            }
            if (c == '"') {
                if (buffer->sgetc() == '"') {  // "" means one quote character
                    buffer->sbumpc();
                    field += '"';
                } else {
                    quoted = false;
                    closed_quote = true;
                }
                continue;
            }
            if (c == '\r' && buffer->sgetc() == '\n') continue;
            if (c == '\n') current_line_++;
            field += static_cast<char>(c);
            continue;
        }

        if (c == eof) break;
        if (c == '\n') {
            current_line_++;
            break;
        }
        if (c == '\r' && (buffer->sgetc() == '\n' || buffer->sgetc() == eof)) continue;
        if (c == delimiter_) {
            fields.push_back(std::move(field));
            field.clear();
            closed_quote = false;
        } else if (closed_quote) {
            error = "text after a closing quote";
        } else if (c == '"' && field.empty()) {
            quoted = true;
        } else {
            field += static_cast<char>(c);
        }
    }
    fields.push_back(std::move(field));
    return true;
}

char detect_delimiter(std::istream& in) {
    std::string header;
    std::getline(in, header);
    in.clear();
    in.seekg(0);
    return header.find(';') != std::string::npos ? ';' : ',';
}
