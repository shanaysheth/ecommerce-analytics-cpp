// Growable array. Capacity doubles when full, so push_back is amortised O(1).
#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cassert>
#include <cstddef>
#include <utility>

template <typename T>
class DynamicArray {
public:
    DynamicArray() = default;
    ~DynamicArray() { delete[] data_; }

    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    DynamicArray(DynamicArray&& other) noexcept { swap(other); }
    DynamicArray& operator=(DynamicArray&& other) noexcept {
        swap(other);
        return *this;
    }

    // Takes the value by copy, so push_back(array[0]) stays safe while growing.
    void push_back(T value) {
        if (size_ == capacity_) grow();
        data_[size_++] = std::move(value);
    }

    // Keeps the capacity so the array can be refilled without reallocating.
    void clear() { size_ = 0; }

    T& operator[](std::size_t i) {
        assert(i < size_);
        return data_[i];
    }
    const T& operator[](std::size_t i) const {
        assert(i < size_);
        return data_[i];
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    void grow() {
        std::size_t new_capacity = capacity_ == 0 ? 8 : capacity_ * 2;
        T* bigger = new T[new_capacity];
        for (std::size_t i = 0; i < size_; i++) bigger[i] = std::move(data_[i]);
        delete[] data_;
        data_ = bigger;
        capacity_ = new_capacity;
    }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

#endif
