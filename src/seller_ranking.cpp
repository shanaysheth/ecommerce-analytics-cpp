#include "analysis.h"
#include "containers/merge_sort.h"

// Seller revenue is the sum of the prices of the seller's own order items.
// Freight is not included, and neither are items from cancelled or
// unavailable orders.
DynamicArray<Seller> rank_sellers(const Store& store) {
    HashTable<Seller> totals;
    for (const OrderItem& item : store.items) {
        if (item.order != kNotFound && !counts_as_sale(store.orders[item.order])) continue;
        Seller& seller = totals.find_or_insert(item.seller_id);
        seller.items++;
        seller.cents += item.price_cents;
    }

    DynamicArray<Seller> ranking;
    totals.for_each([&](const std::string& id, const Seller& seller) {
        ranking.push_back(Seller{id, seller.items, seller.cents});
    });
    merge_sort(ranking, [](const Seller& a, const Seller& b) {
        return a.cents != b.cents ? a.cents > b.cents : a.id < b.id;
    });
    return ranking;
}
