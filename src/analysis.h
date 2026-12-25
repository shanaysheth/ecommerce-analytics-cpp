// The analyses. Each returns its result so that it can be printed or tested.
#ifndef ANALYSIS_H
#define ANALYSIS_H

#include <string>

#include "structs.h"

struct Count {
    std::string key;
    long long count = 0;
};

struct PaymentType {
    std::string name;
    long long count = 0;
    long long cents = 0;
};

struct PaymentSummary {
    long long payments = 0;
    long long total_cents = 0;
    long long fulfilled_cents = 0;  // without cancelled and unavailable orders
    DynamicArray<PaymentType> types;  // by name
};

struct Seller {
    std::string id;
    long long items = 0;
    long long cents = 0;
};

// False for orders whose status is canceled or unavailable.
bool counts_as_sale(const Order& order);

// order_analysis.cpp
DynamicArray<Count> orders_by_status(const Store& store);   // by status name
DynamicArray<Count> orders_by_month(const Store& store);    // oldest first
DynamicArray<Count> orders_by_country(const Store& store);  // largest first
DynamicArray<Count> orders_by_city(const Store& store);     // largest first

// payment_analysis.cpp
PaymentSummary summarise_payments(const Store& store);

// seller_ranking.cpp: highest revenue first
DynamicArray<Seller> rank_sellers(const Store& store);

// category_analysis.cpp: order items per category, largest first
DynamicArray<Count> items_by_category(const Store& store);

// Shared helpers for turning a table of totals into a sorted list.
DynamicArray<Count> to_counts(const HashTable<long long>& table);
void sort_by_key(DynamicArray<Count>& counts);
void sort_largest_first(DynamicArray<Count>& counts);

#endif
