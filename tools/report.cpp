// Prints every result and its timing as tab-separated lines, for crosscheck.py.
#include <chrono>
#include <iostream>

#include "analysis.h"
#include "file_reader.h"
#include "money.h"

using Clock = std::chrono::steady_clock;

static double since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

template <typename Analysis>
static auto timed(const char* name, const Store& store, Analysis analysis) {
    Clock::time_point start = Clock::now();
    auto result = analysis(store);
    std::cout << "time\t" << name << "\t" << since(start) << "\n";
    return result;
}

static void print(const char* name, const DynamicArray<Count>& counts) {
    for (const Count& c : counts) std::cout << name << "\t" << c.key << "\t" << c.count << "\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: report data-folder\n";
        return 2;
    }
    Store store;
    Clock::time_point start = Clock::now();
    if (!load_store(argv[1], store, std::cerr)) return 1;
    std::cout << "time\tload\t" << since(start) << "\n";

    for (const FileReport& r : store.reports)
        std::cout << "file\t" << r.file << "\t" << r.loaded << "\t" << r.skipped << "\t" << r.bad
                  << "\n";

    print("status", timed("orders by status", store, orders_by_status));
    print("month", timed("orders by month", store, orders_by_month));
    print("country", timed("orders by country", store, orders_by_country));
    print("city", timed("orders by city", store, orders_by_city));
    print("category", timed("product categories", store, items_by_category));

    PaymentSummary payments = timed("payment summary", store, summarise_payments);
    std::cout << "total\tall\t" << payments.payments << "\t" << format_cents(payments.total_cents)
              << "\n";
    std::cout << "total\tfulfilled\t0\t" << format_cents(payments.fulfilled_cents) << "\n";
    for (const PaymentType& t : payments.types)
        std::cout << "type\t" << t.name << "\t" << t.count << "\t" << format_cents(t.cents) << "\n";

    for (const Seller& s : timed("seller ranking", store, rank_sellers))
        std::cout << "seller\t" << s.id << "\t" << s.items << "\t" << format_cents(s.cents) << "\n";

    // Look up every customer by ID, as the menu does.
    start = Clock::now();
    std::size_t found = 0, orders = 0;
    for (const Customer& customer : store.customers) {
        const std::size_t* position = store.customer_by_id.find(customer.id);
        if (!position) continue;
        found++;
        for (std::size_t o : store.customers[*position].orders) orders += !store.orders[o].id.empty();
    }
    std::cout << "time\tall customer lookups\t" << since(start) << "\n";
    std::cout << "lookups\t" << found << "\t" << orders << "\n";

    for (const Order& o : store.orders) {
        long long paid = 0;
        for (const Payment& p : o.payments) paid += p.cents;
        std::cout << "order\t" << o.id << "\t" << o.customer_id << "\t" << o.status << "\t"
                  << o.purchased << "\t" << o.delivered << "\t" << o.payments.size() << "\t"
                  << format_cents(paid) << "\n";
    }

    std::cout << "table\tcustomers\t" << store.customer_by_id.size() << "\t"
              << store.customer_by_id.bucket_count() << "\t"
              << store.customer_by_id.longest_chain() << "\n";
    std::cout << "table\torders\t" << store.order_by_id.size() << "\t"
              << store.order_by_id.bucket_count() << "\t" << store.order_by_id.longest_chain()
              << "\n";
}
