#include <utility>

#include "analysis.h"
#include "containers/merge_sort.h"

namespace {

void add(const Payment& payment, bool sale, PaymentSummary& summary, HashTable<PaymentType>& types) {
    summary.payments++;
    summary.total_cents += payment.cents;
    if (sale) summary.fulfilled_cents += payment.cents;
    PaymentType& type = types.find_or_insert(payment.type);
    type.count++;
    type.cents += payment.cents;
}

}  // namespace

PaymentSummary summarise_payments(const Store& store) {
    PaymentSummary summary;
    HashTable<PaymentType> types;
    for (const Order& order : store.orders)
        for (const Payment& payment : order.payments)
            add(payment, counts_as_sale(order), summary, types);
    // The status of an unknown order is unknown, so these are not excluded.
    for (const Payment& payment : store.unmatched_payments) add(payment, true, summary, types);

    types.for_each([&](const std::string& name, const PaymentType& totals) {
        summary.types.push_back(PaymentType{name, totals.count, totals.cents});
    });
    merge_sort(summary.types,
               [](const PaymentType& a, const PaymentType& b) { return a.name < b.name; });
    return summary;
}
