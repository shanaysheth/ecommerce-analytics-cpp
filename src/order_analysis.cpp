#include "analysis.h"

#include "containers/merge_sort.h"

bool counts_as_sale(const Order& order) {
    return order.status != "canceled" && order.status != "unavailable";
}

DynamicArray<Count> to_counts(const HashTable<long long>& table) {
    DynamicArray<Count> counts;
    table.for_each([&](const std::string& key, long long count) {
        counts.push_back(Count{key, count});
    });
    return counts;
}

void sort_by_key(DynamicArray<Count>& counts) {
    merge_sort(counts, [](const Count& a, const Count& b) { return a.key < b.key; });
}

// Ties are broken by name so the output does not depend on hash order.
void sort_largest_first(DynamicArray<Count>& counts) {
    merge_sort(counts, [](const Count& a, const Count& b) {
        return a.count != b.count ? a.count > b.count : a.key < b.key;
    });
}

DynamicArray<Count> orders_by_status(const Store& store) {
    HashTable<long long> totals;
    for (const Order& order : store.orders) totals.find_or_insert(order.status)++;
    DynamicArray<Count> counts = to_counts(totals);
    sort_by_key(counts);
    return counts;
}

DynamicArray<Count> orders_by_month(const Store& store) {
    HashTable<long long> totals;
    for (const Order& order : store.orders) totals.find_or_insert(order.purchased.substr(0, 7))++;
    DynamicArray<Count> counts = to_counts(totals);
    sort_by_key(counts);
    return counts;
}

namespace {

// Counts orders by one text field of the customer who placed them.
DynamicArray<Count> orders_by_customer_field(const Store& store, std::string Customer::*field) {
    HashTable<long long> totals;
    for (const Customer& customer : store.customers)
        if (!customer.orders.empty())
            totals.find_or_insert(customer.*field) += static_cast<long long>(customer.orders.size());
    DynamicArray<Count> counts = to_counts(totals);
    sort_largest_first(counts);
    return counts;
}

}  // namespace

DynamicArray<Count> orders_by_country(const Store& store) {
    return orders_by_customer_field(store, &Customer::country);
}

DynamicArray<Count> orders_by_city(const Store& store) {
    return orders_by_customer_field(store, &Customer::city);
}
