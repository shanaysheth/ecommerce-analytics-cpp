#include "analysis.h"

// Counts every order item, whatever the order's status.
DynamicArray<Count> items_by_category(const Store& store) {
    HashTable<long long> totals;
    for (const OrderItem& item : store.items) {
        const std::string* category = store.category_by_product.find(item.product_id);
        totals.find_or_insert(category ? *category : "Unknown")++;
    }
    DynamicArray<Count> counts = to_counts(totals);
    sort_largest_first(counts);
    return counts;
}
