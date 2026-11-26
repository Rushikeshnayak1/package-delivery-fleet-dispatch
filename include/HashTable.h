#ifndef DISPATCH_HASH_TABLE_H
#define DISPATCH_HASH_TABLE_H
#include "LinkedList.h"
#include <functional>
#include <string>
#include <vector>

// Separate chaining and automatic growth keep the average bucket short.
// std::vector only stores buckets; our linked nodes implement collision handling.
template<class T> class HashTable {
public:
    HashTable() : buckets(17), count(0) {}
    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
    T* find(const std::string& key) {
        auto* pair = buckets[index(key)].findIf([&](const Entry& x) { return x.first == key; });
        return pair ? &pair->second : nullptr;
    }
    const T* find(const std::string& key) const {
        const auto* pair = buckets[index(key)].findIf([&](const Entry& x) { return x.first == key; });
        return pair ? &pair->second : nullptr;
    }
    void insert(const std::string& key, const T& value) {
        if (find(key)) throw std::runtime_error("Duplicate key: " + key);
        if ((count + 1) * 4 > buckets.size() * 3) rehash(buckets.size() * 2 + 1);
        buckets[index(key)].pushBack(Entry(key, value)); ++count;
    }
    bool erase(const std::string& key) {
        if (!buckets[index(key)].removeIf([&](const Entry& x) { return x.first == key; })) return false;
        --count; return true;
    }
    template<class F> void forEach(F f) const {
        for (const auto& bucket : buckets) bucket.forEach([&](const Entry& x) { f(x.first, x.second); });
    }
    void swap(HashTable& other) noexcept { buckets.swap(other.buckets); std::swap(count, other.count); }
private:
    using Entry = std::pair<std::string, T>;
    std::vector<LinkedList<Entry>> buckets;
    std::size_t count;
    std::size_t index(const std::string& key) const { return std::hash<std::string>{}(key) % buckets.size(); }
    void rehash(std::size_t capacity) {
        std::vector<LinkedList<Entry>> grown(capacity);
        for (const auto& bucket : buckets) bucket.forEach([&](const Entry& x) {
            grown[std::hash<std::string>{}(x.first) % capacity].pushBack(x);
        });
        buckets.swap(grown);
    }
};
#endif
