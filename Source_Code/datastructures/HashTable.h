#pragma once

#include <cctype>
#include <cstddef>
#include <string>
#include "DynamicArray.h"

namespace i2 {

/**
 * Custom Hash Table with Separate Chaining (no std::unordered_map / std::map).
 * Used for O(1) average-time product lookup by Product ID.
 *
 * Hash Function: Polynomial rolling hash (base 31) on uppercase-normalized keys.
 * Collision Resolution: Singly-linked bucket chains + automatic rehashing at load > 0.75.
 *
 * Time Complexities:
 *   - insert: O(1) average, O(n) worst-case (all keys collide or on rehash)
 *   - search: O(1) average, O(n) worst-case
 *   - remove: O(1) average, O(n) worst-case
 * Space Complexity: O(n + m), where m is bucket capacity
 */
template <typename V>
struct HashNode {
    std::string key;
    V value;
    HashNode<V>* next;

    HashNode(const std::string& k, const V& v) : key(k), value(v), next(nullptr) {}
};

template <typename V>
class HashTable {
public:
    explicit HashTable(std::size_t initialCapacity = 31)
        : m_buckets(nullptr), m_capacity(initialCapacity < 7 ? 7 : initialCapacity), m_size(0) {
        m_buckets = new HashNode<V>*[m_capacity];
        for (std::size_t i = 0; i < m_capacity; ++i) {
            m_buckets[i] = nullptr;
        }
    }

    HashTable(const HashTable& other)
        : m_buckets(nullptr), m_capacity(other.m_capacity), m_size(0) {
        m_buckets = new HashNode<V>*[m_capacity];
        for (std::size_t i = 0; i < m_capacity; ++i) {
            m_buckets[i] = nullptr;
        }
        for (std::size_t i = 0; i < other.m_capacity; ++i) {
            HashNode<V>* curr = other.m_buckets[i];
            while (curr != nullptr) {
                insert(curr->key, curr->value);
                curr = curr->next;
            }
        }
    }

    HashTable& operator=(const HashTable& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        delete[] m_buckets;
        m_capacity = other.m_capacity;
        m_buckets = new HashNode<V>*[m_capacity];
        for (std::size_t i = 0; i < m_capacity; ++i) {
            m_buckets[i] = nullptr;
        }
        for (std::size_t i = 0; i < other.m_capacity; ++i) {
            HashNode<V>* curr = other.m_buckets[i];
            while (curr != nullptr) {
                insert(curr->key, curr->value);
                curr = curr->next;
            }
        }
        return *this;
    }

    ~HashTable() {
        clear();
        delete[] m_buckets;
        m_buckets = nullptr;
    }

    static std::string normalizeKey(const std::string& rawKey) {
        std::string norm;
        norm.reserve(rawKey.size());
        for (char ch : rawKey) {
            norm.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
        }
        return norm;
    }

    std::size_t computeHash(const std::string& key) const {
        std::string norm = normalizeKey(key);
        std::size_t hashVal = 0;
        const std::size_t base = 31;
        for (char ch : norm) {
            hashVal = (hashVal * base + static_cast<unsigned char>(ch)) % m_capacity;
        }
        return hashVal;
    }

    // Returns true if inserted new key, false if updated existing key
    bool insert(const std::string& key, const V& value) {
        if (loadFactor() > 0.75) {
            rehash(nextPrime(m_capacity * 2));
        }
        std::string norm = normalizeKey(key);
        std::size_t idx = computeHash(norm);
        HashNode<V>* curr = m_buckets[idx];
        while (curr != nullptr) {
            if (curr->key == norm) {
                curr->value = value;
                return false;
            }
            curr = curr->next;
        }
        auto* node = new HashNode<V>(norm, value);
        node->next = m_buckets[idx];
        m_buckets[idx] = node;
        ++m_size;
        return true;
    }

    bool search(const std::string& key, V& outValue, int* outSteps = nullptr, std::size_t* outBucket = nullptr) const {
        std::string norm = normalizeKey(key);
        std::size_t idx = computeHash(norm);
        if (outBucket) *outBucket = idx;
        HashNode<V>* curr = m_buckets[idx];
        int steps = 0;
        while (curr != nullptr) {
            ++steps;
            if (curr->key == norm) {
                outValue = curr->value;
                if (outSteps) *outSteps = steps;
                return true;
            }
            curr = curr->next;
        }
        if (outSteps) *outSteps = steps;
        return false;
    }

    bool contains(const std::string& key) const {
        V dummy{};
        return search(key, dummy);
    }

    bool remove(const std::string& key) {
        std::string norm = normalizeKey(key);
        std::size_t idx = computeHash(norm);
        HashNode<V>* curr = m_buckets[idx];
        HashNode<V>* prev = nullptr;
        while (curr != nullptr) {
            if (curr->key == norm) {
                if (prev == nullptr) {
                    m_buckets[idx] = curr->next;
                } else {
                    prev->next = curr->next;
                }
                delete curr;
                --m_size;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    void clear() noexcept {
        for (std::size_t i = 0; i < m_capacity; ++i) {
            HashNode<V>* curr = m_buckets[i];
            while (curr != nullptr) {
                HashNode<V>* nextNode = curr->next;
                delete curr;
                curr = nextNode;
            }
            m_buckets[i] = nullptr;
        }
        m_size = 0;
    }

    std::size_t size() const noexcept { return m_size; }
    std::size_t capacity() const noexcept { return m_capacity; }
    bool isEmpty() const noexcept { return m_size == 0; }

    double loadFactor() const noexcept {
        return (m_capacity == 0) ? 0.0 : static_cast<double>(m_size) / static_cast<double>(m_capacity);
    }

    // Counts extra chained nodes beyond the first node in each occupied bucket
    std::size_t collisionCount() const noexcept {
        std::size_t collisions = 0;
        for (std::size_t i = 0; i < m_capacity; ++i) {
            HashNode<V>* curr = m_buckets[i];
            if (curr != nullptr) {
                curr = curr->next;
                while (curr != nullptr) {
                    ++collisions;
                    curr = curr->next;
                }
            }
        }
        return collisions;
    }

    std::size_t occupiedBuckets() const noexcept {
        std::size_t occupied = 0;
        for (std::size_t i = 0; i < m_capacity; ++i) {
            if (m_buckets[i] != nullptr) {
                ++occupied;
            }
        }
        return occupied;
    }

    DynamicArray<std::string> bucketKeys(std::size_t bucketIndex) const {
        DynamicArray<std::string> keys;
        if (bucketIndex >= m_capacity) {
            return keys;
        }
        HashNode<V>* curr = m_buckets[bucketIndex];
        while (curr != nullptr) {
            keys.pushBack(curr->key);
            curr = curr->next;
        }
        return keys;
    }

private:
    static bool isPrime(std::size_t n) {
        if (n < 2) return false;
        for (std::size_t i = 2; i * i <= n; ++i) {
            if (n % i == 0) return false;
        }
        return true;
    }

    static std::size_t nextPrime(std::size_t n) {
        while (!isPrime(n)) {
            ++n;
        }
        return n;
    }

    void rehash(std::size_t newCapacity) {
        HashNode<V>** oldBuckets = m_buckets;
        std::size_t oldCapacity = m_capacity;

        m_capacity = newCapacity;
        m_buckets = new HashNode<V>*[m_capacity];
        for (std::size_t i = 0; i < m_capacity; ++i) {
            m_buckets[i] = nullptr;
        }
        m_size = 0;

        for (std::size_t i = 0; i < oldCapacity; ++i) {
            HashNode<V>* curr = oldBuckets[i];
            while (curr != nullptr) {
                HashNode<V>* nextNode = curr->next;
                insert(curr->key, curr->value);
                delete curr;
                curr = nextNode;
            }
        }
        delete[] oldBuckets;
    }

    HashNode<V>** m_buckets;
    std::size_t m_capacity;
    std::size_t m_size;
};

} // namespace i2
