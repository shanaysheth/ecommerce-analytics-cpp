// Hash table with string keys and separate chaining.
// The table grows when the load factor would pass 0.75, so lookup and insert
// are O(1) on average and O(n) in the worst case.
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <cstddef>
#include <string>
#include <utility>

#include "linked_list.h"

template <typename V>
class HashTable {
    struct Entry {
        std::string key;
        V value;
    };

public:
    HashTable() : buckets_(new LinkedList<Entry>[kStartBuckets]), bucket_count_(kStartBuckets) {}
    ~HashTable() { delete[] buckets_; }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Returns the value for key, adding a default value if the key is new.
    V& find_or_insert(const std::string& key) {
        if (V* found = find(key)) return *found;
        if ((size_ + 1) * 4 > bucket_count_ * 3) resize(bucket_count_ * 2 + 1);
        size_++;
        return buckets_[index(key, bucket_count_)].push_back(Entry{key, V()}).value;
    }

    // Returns false and changes nothing if the key is already present.
    bool insert(const std::string& key, V value) {
        std::size_t before = size_;
        V& slot = find_or_insert(key);
        if (size_ == before) return false;
        slot = std::move(value);
        return true;
    }

    const V* find(const std::string& key) const {
        for (const Entry& entry : buckets_[index(key, bucket_count_)])
            if (entry.key == key) return &entry.value;
        return nullptr;
    }
    V* find(const std::string& key) {
        return const_cast<V*>(static_cast<const HashTable&>(*this).find(key));
    }

    // Calls visit(key, value) once per entry, in no particular order.
    template <typename Visit>
    void for_each(Visit visit) const {
        for (std::size_t i = 0; i < bucket_count_; i++)
            for (const Entry& entry : buckets_[i]) visit(entry.key, entry.value);
    }

    std::size_t size() const { return size_; }
    std::size_t bucket_count() const { return bucket_count_; }

    std::size_t longest_chain() const {
        std::size_t longest = 0;
        for (std::size_t i = 0; i < bucket_count_; i++)
            if (buckets_[i].size() > longest) longest = buckets_[i].size();
        return longest;
    }

private:
    static const std::size_t kStartBuckets = 11;

    // djb2 string hash.
    static std::size_t index(const std::string& key, std::size_t buckets) {
        unsigned long long hash = 5381;
        for (unsigned char c : key) hash = hash * 33 + c;
        return static_cast<std::size_t>(hash % buckets);
    }

    void resize(std::size_t new_count) {
        LinkedList<Entry>* bigger = new LinkedList<Entry>[new_count];
        for (std::size_t i = 0; i < bucket_count_; i++) {
            while (!buckets_[i].empty()) {
                std::size_t target = index(buckets_[i].front().key, new_count);
                buckets_[i].move_front_to(bigger[target]);
            }
        }
        delete[] buckets_;
        buckets_ = bigger;
        bucket_count_ = new_count;
    }

    LinkedList<Entry>* buckets_;
    std::size_t bucket_count_;
    std::size_t size_ = 0;
};

#endif
