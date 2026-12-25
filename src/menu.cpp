#include "menu.h"

#include <cstdio>
#include <string>

#include "analysis.h"
#include "containers/merge_sort.h"
#include "money.h"

namespace {

const std::size_t kTopSellers = 10;
const std::size_t kTopCategories = 20;
const std::size_t kMaxEcho = 60;

// Reads one line without surrounding spaces. Returns false when input ends.
bool read_line(std::istream& in, std::string& line) {
    if (!std::getline(in, line)) return false;
    std::size_t first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos) {
        line.clear();
        return true;
    }
    std::size_t last = line.find_last_not_of(" \t\r");
    line = line.substr(first, last - first + 1);
    return true;
}

// Shows a menu and returns the chosen number from 1 to count.
// Returns count (the last entry, which leaves the menu) when input ends.
int choose(std::istream& in, std::ostream& out, const char* title, const char* const* entries,
           int count) {
    while (true) {
        out << "\n==== " << title << " ====\n";
        for (int i = 0; i < count; i++) out << i + 1 << ". " << entries[i] << "\n";
        out << "Enter your choice: ";
        std::string line;
        if (!read_line(in, line)) {
            out << "\n";
            return count;
        }
        if (line.size() == 1 && line[0] >= '1' && line[0] < '1' + count) return line[0] - '0';
        out << "Invalid choice. Enter a number from 1 to " << count << ".\n";
    }
}

std::string percent(long long part, long long whole) {
    char text[16];
    std::snprintf(text, sizeof text, "%.2f%%", whole ? 100.0 * part / whole : 0.0);
    return text;
}

void show_customer(const Store& store, const std::string& id, std::ostream& out) {
    const std::size_t* position = store.customer_by_id.find(id);
    if (!position) {
        out << "Customer not found: " << id.substr(0, kMaxEcho)
            << (id.size() > kMaxEcho ? "..." : "") << "\n";
        return;
    }
    const Customer& customer = store.customers[*position];
    out << "\nCustomer ID   : " << customer.id << "\nSubscriber ID : " << customer.subscriber_id
        << "\nCity          : " << customer.city << "\nCountry       : " << customer.country
        << "\n";

    for (std::size_t index : customer.orders) {
        const Order& order = store.orders[index];
        out << "\nOrder " << order.id << "\n  status " << order.status << ", purchased "
            << order.purchased << ", delivered "
            << (order.delivered.empty() ? "-" : order.delivered.c_str()) << "\n";

        DynamicArray<const Payment*> payments;
        for (const Payment& payment : order.payments) payments.push_back(&payment);
        merge_sort(payments, [](const Payment* a, const Payment* b) {
            return a->sequential < b->sequential;
        });
        for (const Payment* payment : payments)
            out << "  payment " << payment->sequential << ": " << payment->type << ", "
                << payment->installments << " installment(s), " << format_cents(payment->cents)
                << "\n";
        if (payments.empty()) out << "  no payments recorded\n";
    }
    out << "\nOrders: " << customer.orders.size() << "\n";
}

void show_counts(const char* title, const DynamicArray<Count>& counts, std::size_t limit,
                 std::ostream& out) {
    out << "\n" << title << "\n";
    for (std::size_t i = 0; i < counts.size() && i < limit; i++)
        out << i + 1 << ". " << counts[i].key << " - " << counts[i].count << "\n";
    if (counts.empty()) out << "No data.\n";
}

void order_menu(const Store& store, std::istream& in, std::ostream& out) {
    const char* entries[] = {"Orders by status", "Orders by month", "Orders by country",
                             "Orders by city", "Back"};
    const std::size_t all = kNotFound;
    while (true) {
        switch (choose(in, out, "Order Insights", entries, 5)) {
            case 1: show_counts("Orders by status", orders_by_status(store), all, out); break;
            case 2: show_counts("Orders by month", orders_by_month(store), all, out); break;
            case 3: show_counts("Orders by country", orders_by_country(store), all, out); break;
            case 4: show_counts("Orders by city", orders_by_city(store), all, out); break;
            default: return;
        }
    }
}

void payment_menu(const Store& store, std::istream& in, std::ostream& out) {
    const char* entries[] = {"Payment totals", "Payments by type", "Back"};
    while (true) {
        int choice = choose(in, out, "Payment Insights", entries, 3);
        if (choice == 3) return;
        PaymentSummary summary = summarise_payments(store);
        if (choice == 1) {
            out << "\nPayments recorded                  : " << summary.payments
                << "\nTotal of all payments              : " << format_cents(summary.total_cents)
                << "\nWithout cancelled and unavailable  : "
                << format_cents(summary.fulfilled_cents) << "\n";
        } else {
            out << "\nType: count (share of payments), value (share of value)\n";
            for (const PaymentType& type : summary.types)
                out << type.name << ": " << type.count << " ("
                    << percent(type.count, summary.payments) << "), " << format_cents(type.cents)
                    << " (" << percent(type.cents, summary.total_cents) << ")\n";
        }
    }
}

void show_sellers(const Store& store, std::ostream& out) {
    DynamicArray<Seller> ranking = rank_sellers(store);
    out << "\nTop sellers by item price, without freight,\n"
           "cancelled orders or unavailable orders\n";
    for (std::size_t i = 0; i < ranking.size() && i < kTopSellers; i++)
        out << i + 1 << ". " << ranking[i].id << " - " << format_cents(ranking[i].cents)
            << " from " << ranking[i].items << " item(s)\n";
    if (ranking.empty()) out << "No data.\n";
}

}  // namespace

void print_load_summary(const Store& store, std::ostream& out) {
    for (const FileReport& report : store.reports) {
        out << report.file << ": " << report.loaded << " rows loaded";
        if (report.skipped) out << ", " << report.skipped << " without an ID skipped";
        out << ", " << report.bad << " bad\n";
        for (const std::string& example : report.examples) out << "    " << example << "\n";
    }
    if (store.orders_without_customer)
        out << "Orders with an unknown customer: " << store.orders_without_customer << "\n";
    if (!store.unmatched_payments.empty())
        out << "Payments for an unknown order: " << store.unmatched_payments.size() << "\n";
    if (store.items_without_order)
        out << "Items for an unknown order: " << store.items_without_order << "\n";
}

void run_menu(const Store& store, std::istream& in, std::ostream& out) {
    const char* entries[] = {"Look up a customer",   "Order insights",     "Payment insights",
                             "Top sellers by revenue", "Top product categories", "Exit"};
    while (true) {
        switch (choose(in, out, "Fecom Analytics", entries, 6)) {
            case 1: {
                out << "Enter customer ID: ";
                std::string id;
                if (read_line(in, id)) show_customer(store, id, out);
                break;
            }
            case 2: order_menu(store, in, out); break;
            case 3: payment_menu(store, in, out); break;
            case 4: show_sellers(store, out); break;
            case 5:
                show_counts("Top product categories by items sold (all order statuses)",
                            items_by_category(store), kTopCategories, out);
                break;
            default: out << "Goodbye.\n"; return;
        }
    }
}
