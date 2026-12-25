// Stable top-down merge sort: O(n log n) time, O(n) extra space.
#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include <cstddef>
#include <memory>
#include <utility>

#include "dynamic_array.h"

namespace merge_sort_detail {

// Sorts items[left, right) using buffer as scratch space.
template <typename T, typename Less>
void sort_range(T* items, T* buffer, std::size_t left, std::size_t right, Less less) {
    if (right - left < 2) return;
    std::size_t middle = left + (right - left) / 2;
    sort_range(items, buffer, left, middle, less);
    sort_range(items, buffer, middle, right, less);

    std::size_t a = left, b = middle, out = left;
    while (a < middle && b < right) {
        // Take from the right only when strictly smaller, which keeps ties in order.
        if (less(items[b], items[a]))
            buffer[out++] = std::move(items[b++]);
        else
            buffer[out++] = std::move(items[a++]);
    }
    while (a < middle) buffer[out++] = std::move(items[a++]);
    while (b < right) buffer[out++] = std::move(items[b++]);
    for (std::size_t i = left; i < right; i++) items[i] = std::move(buffer[i]);
}

}  // namespace merge_sort_detail

template <typename T, typename Less>
void merge_sort(DynamicArray<T>& items, Less less) {
    if (items.size() < 2) return;
    std::unique_ptr<T[]> buffer(new T[items.size()]);
    merge_sort_detail::sort_range(items.begin(), buffer.get(), 0, items.size(), less);
}

#endif
