#pragma once

#include <cstddef>
#include <functional>
#include "DynamicArray.h"

namespace i2 {

/**
 * Custom Singly Linked List implemented from scratch (no std::list).
 * Primary sequential storage structure for Product records in ISLAMABADINTERIOR.
 *
 * Time Complexities:
 *   - insertAtHead: O(1)
 *   - insertAtTail: O(1) (maintains tail pointer)
 *   - search:       O(n)
 *   - update:       O(n)
 *   - deleteByPred: O(n)
 *   - traverse:     O(n)
 * Space Complexity: O(n)
 */
template <typename T>
struct ListNode {
    T data;
    ListNode<T>* next;

    explicit ListNode(const T& val) : data(val), next(nullptr) {}
};

template <typename T>
class SinglyLinkedList {
public:
    SinglyLinkedList() : m_head(nullptr), m_tail(nullptr), m_size(0) {}

    SinglyLinkedList(const SinglyLinkedList& other)
        : m_head(nullptr), m_tail(nullptr), m_size(0) {
        ListNode<T>* curr = other.m_head;
        while (curr != nullptr) {
            insertAtTail(curr->data);
            curr = curr->next;
        }
    }

    SinglyLinkedList& operator=(const SinglyLinkedList& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        ListNode<T>* curr = other.m_head;
        while (curr != nullptr) {
            insertAtTail(curr->data);
            curr = curr->next;
        }
        return *this;
    }

    ~SinglyLinkedList() {
        clear();
    }

    void insertAtHead(const T& value) {
        auto* node = new ListNode<T>(value);
        node->next = m_head;
        m_head = node;
        if (m_tail == nullptr) {
            m_tail = node;
        }
        ++m_size;
    }

    void insertAtTail(const T& value) {
        auto* node = new ListNode<T>(value);
        if (m_tail == nullptr) {
            m_head = m_tail = node;
        } else {
            m_tail->next = node;
            m_tail = node;
        }
        ++m_size;
    }

    bool insertAt(std::size_t index, const T& value) {
        if (index > m_size) {
            return false;
        }
        if (index == 0) {
            insertAtHead(value);
            return true;
        }
        if (index == m_size) {
            insertAtTail(value);
            return true;
        }
        ListNode<T>* prev = m_head;
        for (std::size_t i = 0; i + 1 < index; ++i) {
            prev = prev->next;
        }
        auto* node = new ListNode<T>(value);
        node->next = prev->next;
        prev->next = node;
        ++m_size;
        return true;
    }

    bool deleteFirstWhere(const std::function<bool(const T&)>& predicate) {
        ListNode<T>* curr = m_head;
        ListNode<T>* prev = nullptr;
        while (curr != nullptr) {
            if (predicate(curr->data)) {
                if (prev == nullptr) {
                    m_head = curr->next;
                } else {
                    prev->next = curr->next;
                }
                if (curr == m_tail) {
                    m_tail = prev;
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

    T* findFirstWhere(const std::function<bool(const T&)>& predicate, int* outSteps = nullptr) {
        ListNode<T>* curr = m_head;
        int steps = 0;
        while (curr != nullptr) {
            ++steps;
            if (predicate(curr->data)) {
                if (outSteps) *outSteps = steps;
                return &(curr->data);
            }
            curr = curr->next;
        }
        if (outSteps) *outSteps = steps;
        return nullptr;
    }

    const T* findFirstWhere(const std::function<bool(const T&)>& predicate, int* outSteps = nullptr) const {
        ListNode<T>* curr = m_head;
        int steps = 0;
        while (curr != nullptr) {
            ++steps;
            if (predicate(curr->data)) {
                if (outSteps) *outSteps = steps;
                return &(curr->data);
            }
            curr = curr->next;
        }
        if (outSteps) *outSteps = steps;
        return nullptr;
    }

    bool updateFirstWhere(const std::function<bool(const T&)>& predicate, const T& newValue) {
        T* found = findFirstWhere(predicate);
        if (found != nullptr) {
            *found = newValue;
            return true;
        }
        return false;
    }

    void traverse(const std::function<void(const T&, std::size_t)>& visitor) const {
        ListNode<T>* curr = m_head;
        std::size_t idx = 0;
        while (curr != nullptr) {
            visitor(curr->data, idx++);
            curr = curr->next;
        }
    }

    DynamicArray<T> toArray() const {
        DynamicArray<T> result(m_size);
        ListNode<T>* curr = m_head;
        while (curr != nullptr) {
            result.pushBack(curr->data);
            curr = curr->next;
        }
        return result;
    }

    void clear() noexcept {
        ListNode<T>* curr = m_head;
        while (curr != nullptr) {
            ListNode<T>* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        m_head = nullptr;
        m_tail = nullptr;
        m_size = 0;
    }

    std::size_t size() const noexcept { return m_size; }
    bool isEmpty() const noexcept { return m_size == 0; }
    const ListNode<T>* head() const noexcept { return m_head; }
    const ListNode<T>* tail() const noexcept { return m_tail; }

private:
    ListNode<T>* m_head;
    ListNode<T>* m_tail;
    std::size_t m_size;
};

} // namespace i2
