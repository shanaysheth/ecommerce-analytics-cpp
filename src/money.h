// Money is held as a whole number of cents, so sums are exact.
#ifndef MONEY_H
#define MONEY_H

#include <string>

// Accepts "12", "12.3" and "12.34". Returns false for anything else,
// including negative values and fractions of a cent.
inline bool parse_cents(const std::string& text, long long& cents) {
    std::size_t i = 0;
    long long whole = 0;
    std::size_t digits = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        whole = whole * 10 + (text[i++] - '0');
        if (++digits > 12) return false;  // keeps totals far from overflow
    }
    if (digits == 0) return false;

    long long fraction = 0;
    if (i < text.size() && text[i] == '.') {
        i++;
        std::size_t places = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
            if (places < 2)
                fraction = fraction * 10 + (text[i] - '0');
            else if (text[i] != '0')
                return false;
            places++;
            i++;
        }
        if (places == 0) return false;
        if (places == 1) fraction *= 10;
    }
    if (i != text.size()) return false;
    cents = whole * 100 + fraction;
    return true;
}

// Expects a value of zero or more.
inline std::string format_cents(long long cents) {
    std::string fraction = std::to_string(cents % 100);
    if (fraction.size() < 2) fraction = "0" + fraction;
    return std::to_string(cents / 100) + "." + fraction;
}

#endif
