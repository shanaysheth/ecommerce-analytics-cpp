// The records loaded from the CSV files and the indexes over them.
#ifndef STRUCTS_H
#define STRUCTS_H

#include <cstddef>
#include <string>

#include "containers/dynamic_array.h"
#include "containers/hash_table.h"
#include "containers/linked_list.h"

const std::size_t kNotFound = static_cast<std::size_t>(-1);

struct Customer {
    std::string id;
    std::string subscriber_id;
    std::string city;
    std::string country;
    LinkedList<std::size_t> orders;  // positions in Store::orders
};

struct Payment {
    int sequential = 0;
    int installments = 0;
    std::string type;
    long long cents = 0;
};

struct Order {
    std::string id;
    std::string customer_id;
    std::string status;
    std::string purchased;
    std::string delivered;  // empty if not delivered
    LinkedList<Payment> payments;
};

struct OrderItem {
    std::size_t order = kNotFound;  // position in Store::orders
    std::string product_id;
    std::string seller_id;
    long long price_cents = 0;
};

// What happened while reading one file.
struct FileReport {
    std::string file;
    std::size_t loaded = 0;
    std::size_t skipped = 0;  // valid rows that have nothing to index
    std::size_t bad = 0;
    DynamicArray<std::string> examples;  // the first few bad rows
};

struct Store {
    DynamicArray<Customer> customers;
    HashTable<std::size_t> customer_by_id;
    DynamicArray<Order> orders;
    HashTable<std::size_t> order_by_id;
    DynamicArray<OrderItem> items;
    HashTable<std::string> category_by_product;
    LinkedList<Payment> unmatched_payments;  // payments for an unknown order

    DynamicArray<FileReport> reports;
    std::size_t orders_without_customer = 0;
    std::size_t items_without_order = 0;
};

#endif
