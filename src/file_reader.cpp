#include "file_reader.h"

#include <fstream>
#include <utility>

#include "csv.h"
#include "money.h"

namespace {

const std::size_t kMaxExamples = 3;
const int kMaxColumns = 6;

const char* const kCustomersFile = "Fecom Inc Customer List.csv";
const char* const kOrdersFile = "Fecom Inc Orders.csv";
const char* const kPaymentsFile = "Fecom Inc Order Payments.csv";
const char* const kItemsFile = "Fecom Inc Order Items.csv";
const char* const kProductsFile = "Fecom Inc Products.csv";

// The wanted columns of one row, in the order they were asked for.
struct Row {
    const DynamicArray<std::string>* fields;
    std::size_t at[kMaxColumns];
    const std::string& operator[](int i) const { return (*fields)[at[i]]; }
};

// What a row handler did with a row. A non-null error marks the row as bad.
struct Result {
    const char* error;
    bool skipped;
};
const Result kLoaded = {nullptr, false};
const Result kSkipped = {nullptr, true};
Result bad(const char* reason) { return {reason, false}; }

void note_bad(FileReport& report, std::size_t line, const char* reason) {
    report.bad++;
    if (report.examples.size() < kMaxExamples)
        report.examples.push_back("line " + std::to_string(line) + ": " + reason);
}

// Reads one file, finds the wanted columns by name and passes each row to handle.
template <typename Handle>
bool read_table(const std::string& folder, const char* name, const char* const* columns,
                int column_count, Store& store, std::ostream& errors, Handle handle) {
    std::ifstream file(folder + "/" + name, std::ios::binary);
    if (!file) {
        errors << "Cannot open " << folder << "/" << name << "\n";
        return false;
    }

    CsvReader reader(file, detect_delimiter(file));
    DynamicArray<std::string> fields;
    const char* error = nullptr;
    if (!reader.next(fields, error) || error) {
        errors << name << " has no readable header row\n";
        return false;
    }
    Row row{&fields, {}};
    std::size_t width = fields.size();
    for (int c = 0; c < column_count; c++) {
        std::size_t i = 0;
        while (i < width && fields[i] != columns[c]) i++;
        if (i == width) {
            errors << name << " has no column named " << columns[c] << "\n";
            return false;
        }
        row.at[c] = i;
    }

    FileReport report;
    report.file = name;
    while (reader.next(fields, error)) {
        if (!error && fields.size() != width) error = "wrong number of fields";
        if (error) {
            note_bad(report, reader.line(), error);
            continue;
        }
        Result result = handle(row);
        if (result.error)
            note_bad(report, reader.line(), result.error);
        else if (result.skipped)
            report.skipped++;
        else
            report.loaded++;
    }
    if (file.bad()) {
        errors << "Error while reading " << name << "\n";
        return false;
    }
    store.reports.push_back(std::move(report));
    return true;
}

bool parse_count(const std::string& text, int& value) {
    if (text.empty() || text.size() > 6) return false;
    value = 0;
    for (char c : text) {
        if (c < '0' || c > '9') return false;
        value = value * 10 + (c - '0');
    }
    return true;
}

// True if text starts with a year and month such as 2024-03.
bool starts_with_month(const std::string& text) {
    if (text.size() < 7 || text[4] != '-') return false;
    for (int i : {0, 1, 2, 3, 5, 6})
        if (text[i] < '0' || text[i] > '9') return false;
    return true;
}

bool load_customers(const std::string& folder, Store& store, std::ostream& errors) {
    const char* columns[] = {"Customer_Trx_ID", "Subscriber_ID", "Customer_City", "Customer_Country"};
    return read_table(folder, kCustomersFile, columns, 4, store, errors, [&](const Row& row) {
        if (row[0].empty()) return kSkipped;  // subscriber who has not ordered
        if (!store.customer_by_id.insert(row[0], store.customers.size()))
            return bad("repeated customer ID");
        Customer customer;
        customer.id = row[0];
        customer.subscriber_id = row[1];
        customer.city = row[2];
        customer.country = row[3];
        store.customers.push_back(std::move(customer));
        return kLoaded;
    });
}

bool load_orders(const std::string& folder, Store& store, std::ostream& errors) {
    const char* columns[] = {"Order_ID", "Customer_Trx_ID", "Order_Status",
                             "Order_Purchase_Timestamp", "Order_Delivered_Customer_Date"};
    return read_table(folder, kOrdersFile, columns, 5, store, errors, [&](const Row& row) {
        if (row[0].empty() || row[1].empty() || row[2].empty()) return bad("missing ID or status");
        if (!starts_with_month(row[3])) return bad("unreadable purchase date");
        std::size_t position = store.orders.size();
        if (!store.order_by_id.insert(row[0], position)) return bad("repeated order ID");

        Order order;
        order.id = row[0];
        order.customer_id = row[1];
        order.status = row[2];
        order.purchased = row[3];
        order.delivered = row[4];
        if (const std::size_t* c = store.customer_by_id.find(order.customer_id))
            store.customers[*c].orders.push_back(position);
        else
            store.orders_without_customer++;
        store.orders.push_back(std::move(order));
        return kLoaded;
    });
}

bool load_payments(const std::string& folder, Store& store, std::ostream& errors) {
    const char* columns[] = {"Order_ID", "Payment_Sequential", "Payment_Type",
                             "Payment_Installments", "Payment_Value"};
    return read_table(folder, kPaymentsFile, columns, 5, store, errors, [&](const Row& row) {
        Payment payment;
        if (row[0].empty() || row[2].empty()) return bad("missing order ID or type");
        if (!parse_count(row[1], payment.sequential) || !parse_count(row[3], payment.installments))
            return bad("unreadable number");
        if (!parse_cents(row[4], payment.cents)) return bad("unreadable amount");
        payment.type = row[2];
        if (const std::size_t* o = store.order_by_id.find(row[0]))
            store.orders[*o].payments.push_back(std::move(payment));
        else
            store.unmatched_payments.push_back(std::move(payment));
        return kLoaded;
    });
}

bool load_items(const std::string& folder, Store& store, std::ostream& errors) {
    const char* columns[] = {"Order_ID", "Product_ID", "Seller_ID", "Price"};
    return read_table(folder, kItemsFile, columns, 4, store, errors, [&](const Row& row) {
        OrderItem item;
        if (row[0].empty() || row[1].empty() || row[2].empty()) return bad("missing ID");
        if (!parse_cents(row[3], item.price_cents)) return bad("unreadable price");
        item.product_id = row[1];
        item.seller_id = row[2];
        if (const std::size_t* o = store.order_by_id.find(row[0]))
            item.order = *o;
        else
            store.items_without_order++;
        store.items.push_back(std::move(item));
        return kLoaded;
    });
}

bool load_products(const std::string& folder, Store& store, std::ostream& errors) {
    const char* columns[] = {"Product_ID", "Product_Category_Name"};
    return read_table(folder, kProductsFile, columns, 2, store, errors, [&](const Row& row) {
        if (row[0].empty()) return bad("missing product ID");
        if (!store.category_by_product.insert(row[0], row[1].empty() ? "Unknown" : row[1]))
            return bad("repeated product ID");
        return kLoaded;
    });
}

}  // namespace

bool load_store(const std::string& folder, Store& store, std::ostream& errors) {
    // Check every file first, so all the missing ones are reported together.
    bool all_present = true;
    for (const char* name :
         {kCustomersFile, kOrdersFile, kPaymentsFile, kItemsFile, kProductsFile}) {
        if (!std::ifstream(folder + "/" + name)) {
            errors << "Cannot open " << folder << "/" << name << "\n";
            all_present = false;
        }
    }
    if (!all_present) return false;

    // Customers come before orders, and orders before payments and items.
    return load_customers(folder, store, errors) && load_orders(folder, store, errors) &&
           load_payments(folder, store, errors) && load_items(folder, store, errors) &&
           load_products(folder, store, errors);
}
