// Unit tests for the containers, the CSV reader and the money parser.
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

#include "containers/dynamic_array.h"
#include "containers/hash_table.h"
#include "containers/linked_list.h"
#include "containers/merge_sort.h"
#include "csv.h"
#include "money.h"

static int checks = 0;
static int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        checks++;                                                               \
        if (!(condition)) {                                                     \
            failures++;                                                         \
            std::cout << "FAIL " << __FILE__ << ":" << __LINE__ << " " #condition "\n"; \
        }                                                                       \
    } while (0)

static void test_dynamic_array() {
    DynamicArray<std::string> a;
    CHECK(a.empty() && a.begin() == a.end());
    for (int i = 0; i < 1000; i++) a.push_back(std::to_string(i));
    CHECK(a.size() == 1000 && a.capacity() >= 1000);
    CHECK(a[0] == "0" && a[999] == "999");

    DynamicArray<std::string> b;
    for (int i = 0; i < 8; i++) b.push_back("x");
    b.push_back(b[0]);  // copying an element while the array grows
    CHECK(b.size() == 9 && b[8] == "x" && b[0] == "x");

    DynamicArray<std::string> moved(std::move(a));
    CHECK(moved.size() == 1000 && a.size() == 0);
    moved.clear();
    CHECK(moved.empty() && moved.capacity() >= 1000);
}

static void test_linked_list() {
    LinkedList<int> list;
    CHECK(list.empty());
    for (int i = 1; i <= 5; i++) list.push_back(i);
    int expected = 1;
    for (int value : list) CHECK(value == expected++);
    CHECK(list.size() == 5 && list.front() == 1);

    LinkedList<int> other;
    int* first = &list.front();
    list.move_front_to(other);
    CHECK(list.size() == 4 && other.size() == 1 && &other.front() == first);
    while (!list.empty()) list.move_front_to(other);
    CHECK(other.size() == 5);
    list.push_back(9);  // the tail must have been reset
    CHECK(list.size() == 1 && list.front() == 9);

    LinkedList<int> moved(std::move(other));
    CHECK(moved.size() == 5 && other.empty());
}

static void test_hash_table() {
    HashTable<int> table;
    CHECK(table.find("missing") == nullptr);
    CHECK(table.insert("a", 1));
    CHECK(!table.insert("a", 2) && *table.find("a") == 1);
    CHECK(table.insert("", 7) && *table.find("") == 7);

    int* kept = table.find("a");
    std::size_t start = table.bucket_count();
    for (int i = 0; i < 20000; i++) table.insert("key" + std::to_string(i), i);
    CHECK(table.size() == 20002);
    CHECK(table.bucket_count() > start);
    CHECK(table.size() * 4 <= table.bucket_count() * 3);  // load factor limit
    CHECK(table.longest_chain() < 20);
    CHECK(table.find("a") == kept);  // resizing moves nodes, not values

    bool all_found = true;
    for (int i = 0; i < 20000; i++) {
        const int* value = table.find("key" + std::to_string(i));
        all_found = all_found && value && *value == i;
    }
    CHECK(all_found);

    table.find_or_insert("a")++;
    CHECK(*table.find("a") == 2);
    std::size_t visited = 0;
    table.for_each([&](const std::string&, int) { visited++; });
    CHECK(visited == table.size());
}

static void test_merge_sort() {
    DynamicArray<int> empty;
    merge_sort(empty, [](int a, int b) { return a < b; });
    CHECK(empty.empty());

    DynamicArray<int> numbers;
    unsigned seed = 12345;
    long long sum = 0;
    for (int i = 0; i < 10000; i++) {
        seed = seed * 1103515245u + 12345u;
        numbers.push_back(static_cast<int>(seed % 500));
        sum += numbers[i];
    }
    merge_sort(numbers, [](int a, int b) { return a < b; });
    bool ordered = true;
    long long after = numbers[0];
    for (std::size_t i = 1; i < numbers.size(); i++) {
        ordered = ordered && numbers[i - 1] <= numbers[i];
        after += numbers[i];
    }
    CHECK(ordered && after == sum && numbers.size() == 10000);

    // Stable: equal keys keep their original order.
    DynamicArray<std::pair<int, char>> pairs;
    for (std::pair<int, char> p : {std::pair<int, char>{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}})
        pairs.push_back(p);
    merge_sort(pairs, [](const auto& a, const auto& b) { return a.first < b.first; });
    CHECK(pairs[0].second == 'b' && pairs[1].second == 'd');
    CHECK(pairs[2].second == 'a' && pairs[3].second == 'c');
}

// Parses text and joins fields with '|' and records with '#'. "!" marks an error.
static std::string parse(const std::string& text, char delimiter = ',') {
    std::istringstream in(text);
    CsvReader reader(in, delimiter);
    DynamicArray<std::string> fields;
    const char* error = nullptr;
    std::string result;
    while (reader.next(fields, error)) {
        if (error) result += "!";
        for (std::size_t i = 0; i < fields.size(); i++) result += (i ? "|" : "") + fields[i];
        result += "#";
    }
    return result;
}

static void test_csv() {
    CHECK(parse("a,b,c\n") == "a|b|c#");
    CHECK(parse("a,b,c") == "a|b|c#");             // no final newline
    CHECK(parse("a,,c\n,,\n") == "a||c#||#");      // empty fields keep their place
    CHECK(parse("a,b\r\nc,d\r\n") == "a|b#c|d#");  // Windows line endings
    CHECK(parse("a,b\r") == "a|b#");
    CHECK(parse("\"x,y\",z\n") == "x,y|z#");       // comma inside quotes
    CHECK(parse("\"x;y\";z\n", ';') == "x;y|z#");  // delimiter inside quotes
    CHECK(parse("\"say \"\"hi\"\"\",z\n") == "say \"hi\"|z#");
    CHECK(parse("\"two\r\nlines\",z\n") == "two\nlines|z#");
    CHECK(parse("\"\",z\n") == "|z#");
    CHECK(parse("\xEF\xBB\xBF\"a\",b\n") == "a|b#");  // byte order mark
    CHECK(parse("5\" nail,z\n") == "5\" nail|z#");  // quote inside plain text
    CHECK(parse("\n\na\n\nb\n") == "a#b#");         // blank lines skipped
    CHECK(parse("\"open,z\n") == "!open,z\n#");     // never closed
    CHECK(parse("\"a\"b,z\nok,1\n") == "!a|z#ok|1#");

    std::istringstream in("h\n\n\"a\nb\"\nc\n");
    CsvReader reader(in, ',');
    DynamicArray<std::string> fields;
    const char* error = nullptr;
    reader.next(fields, error);
    CHECK(reader.line() == 1);
    reader.next(fields, error);
    CHECK(reader.line() == 3);
    reader.next(fields, error);
    CHECK(reader.line() == 5);

    std::istringstream semicolons("a;b,c\n"), commas("a,b\n");
    CHECK(detect_delimiter(semicolons) == ';' && detect_delimiter(commas) == ',');
}

static void test_money() {
    long long cents = 0;
    CHECK(parse_cents("99.33", cents) && cents == 9933);
    CHECK(parse_cents("24.3", cents) && cents == 2430);
    CHECK(parse_cents("7", cents) && cents == 700);
    CHECK(parse_cents("0.05", cents) && cents == 5);
    CHECK(parse_cents("1.500", cents) && cents == 150);
    for (const char* text : {"", ".5", "5.", "-1", "1.005", "12a", "1,50", " 1", "1234567890123"})
        CHECK(!parse_cents(text, cents));
    CHECK(format_cents(0) == "0.00" && format_cents(5) == "0.05");
    CHECK(format_cents(1600887212) == "16008872.12");
}

int main() {
    test_dynamic_array();
    test_linked_list();
    test_hash_table();
    test_merge_sort();
    test_csv();
    test_money();
    std::cout << checks - failures << " of " << checks << " checks passed\n";
    return failures ? 1 : 0;
}
