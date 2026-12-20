#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace i2 {

/**
 * Custom DynamicArray<T> implemented from scratch (no std::vector).
 * Manages contiguous heap memory manually with geometric growth (2x).
 *
 * Time Complexities:
 *   - Random access operator[]: O(1)
 *   - pushBack:                 O(1) amortized, O(n) worst-case on resize
 *   - removeAt:                 O(n)
 *   - clear:                    O(1)
 * Space Complexity:             O(n)
 */
template <typename T>
class DynamicArray {
public:
    DynamicArray() : m_data(nullptr), m_size(0), m_capacity(0) {}

    explicit DynamicArray(std::size_t initialCapacity)
        : m_data(nullptr), m_size(0), m_capacity(0) {
        if (initialCapacity > 0) {
            reserve(initialCapacity);
        }
    }

    DynamicArray(const DynamicArray& other)
        : m_data(nullptr), m_size(0), m_capacity(0) {
        if (other.m_size > 0) {
            m_data = new T[other.m_capacity];
            m_capacity = other.m_capacity;
            m_size = other.m_size;
            for (std::size_t i = 0; i < m_size; ++i) {
                m_data[i] = other.m_data[i];
            }
        }
    }

    DynamicArray(DynamicArray&& other) noexcept
        : m_data(other.m_data), m_size(other.m_size), m_capacity(other.m_capacity) {
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) {
            return *this;
        }
        T* newData = nullptr;
        if (other.m_size > 0) {
            newData = new T[other.m_capacity];
            for (std::size_t i = 0; i < other.m_size; ++i) {
                newData[i] = other.m_data[i];
            }
        }
        delete[] m_data;
        m_data = newData;
        m_size = other.m_size;
        m_capacity = (other.m_size > 0) ? other.m_capacity : 0;
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] m_data;
        m_data = other.m_data;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
        return *this;
    }

    ~DynamicArray() {
        delete[] m_data;
        m_data = nullptr;
        m_size = 0;
        m_capacity = 0;
    }

    void reserve(std::size_t newCapacity) {
        if (newCapacity <= m_capacity) {
            return;
        }
        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < m_size; ++i) {
            newData[i] = std::move(m_data[i]);
        }
        delete[] m_data;
        m_data = newData;
        m_capacity = newCapacity;
    }

    void pushBack(const T& value) {
        if (m_size == m_capacity) {
            std::size_t nextCap = (m_capacity == 0) ? 8 : (m_capacity * 2);
            reserve(nextCap);
        }
        m_data[m_size++] = value;
    }

    void pushBack(T&& value) {
        if (m_size == m_capacity) {
            std::size_t nextCap = (m_capacity == 0) ? 8 : (m_capacity * 2);
            reserve(nextCap);
        }
        m_data[m_size++] = std::move(value);
    }

    void removeAt(std::size_t index) {
        if (index >= m_size) {
            throw std::out_of_range("DynamicArray::removeAt index out of range");
        }
        for (std::size_t i = index; i + 1 < m_size; ++i) {
            m_data[i] = std::move(m_data[i + 1]);
        }
        --m_size;
    }

    void clear() noexcept {
        m_size = 0;
    }

    std::size_t size() const noexcept { return m_size; }
    std::size_t capacity() const noexcept { return m_capacity; }
    bool empty() const noexcept { return m_size == 0; }

    T& operator[](std::size_t index) {
        if (index >= m_size) {
            throw std::out_of_range("DynamicArray::operator[] index out of range");
        }
        return m_data[index];
    }

    const T& operator[](std::size_t index) const {
        if (index >= m_size) {
            throw std::out_of_range("DynamicArray::operator[] index out of range");
        }
        return m_data[index];
    }

    T* begin() noexcept { return m_data; }
    T* end() noexcept { return m_data + m_size; }
    const T* begin() const noexcept { return m_data; }
    const T* end() const noexcept { return m_data + m_size; }

private:
    T* m_data;
    std::size_t m_size;
    std::size_t m_capacity;
};

} // namespace i2
