#pragma once

#include <cstddef>
#include <string>
#include "../models/Models.h"
#include "DynamicArray.h"

namespace i2 {

/**
 * Custom FIFO Queue implemented from scratch using linked nodes (no std::queue).
 * Manages pending Purchase Orders in First-In, First-Out order.
 *
 * Time Complexities:
 *   - enqueue:    O(1)
 *   - dequeue:    O(1)
 *   - peek:       O(1)
 *   - removeById: O(n) (for cancelling a specific pending order)
 * Space Complexity: O(n)
 */
struct QueueNode {
    PurchaseOrder data;
    QueueNode* next;

    explicit QueueNode(const PurchaseOrder& order) : data(order), next(nullptr) {}
};

class OrderQueue {
public:
    OrderQueue() : m_front(nullptr), m_rear(nullptr), m_size(0) {}

    OrderQueue(const OrderQueue& other) : m_front(nullptr), m_rear(nullptr), m_size(0) {
        QueueNode* curr = other.m_front;
        while (curr != nullptr) {
            enqueue(curr->data);
            curr = curr->next;
        }
    }

    OrderQueue& operator=(const OrderQueue& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        QueueNode* curr = other.m_front;
        while (curr != nullptr) {
            enqueue(curr->data);
            curr = curr->next;
        }
        return *this;
    }

    ~OrderQueue() {
        clear();
    }

    void enqueue(const PurchaseOrder& order) {
        auto* node = new QueueNode(order);
        if (m_rear == nullptr) {
            m_front = m_rear = node;
        } else {
            m_rear->next = node;
            m_rear = node;
        }
        ++m_size;
    }

    bool dequeue(PurchaseOrder& outOrder) {
        if (m_front == nullptr) {
            return false;
        }
        QueueNode* temp = m_front;
        outOrder = temp->data;
        m_front = m_front->next;
        if (m_front == nullptr) {
            m_rear = nullptr;
        }
        delete temp;
        --m_size;
        return true;
    }

    bool peek(PurchaseOrder& outOrder) const {
        if (m_front == nullptr) {
            return false;
        }
        outOrder = m_front->data;
        return true;
    }

    bool removeById(const std::string& orderId, PurchaseOrder& outOrder) {
        QueueNode* curr = m_front;
        QueueNode* prev = nullptr;
        while (curr != nullptr) {
            if (curr->data.orderId == orderId) {
                outOrder = curr->data;
                if (prev == nullptr) {
                    m_front = curr->next;
                } else {
                    prev->next = curr->next;
                }
                if (curr == m_rear) {
                    m_rear = prev;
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

    bool contains(const std::string& orderId) const {
        QueueNode* curr = m_front;
        while (curr != nullptr) {
            if (curr->data.orderId == orderId) {
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    DynamicArray<PurchaseOrder> toArray() const {
        DynamicArray<PurchaseOrder> result(m_size);
        QueueNode* curr = m_front;
        while (curr != nullptr) {
            result.pushBack(curr->data);
            curr = curr->next;
        }
        return result;
    }

    void clear() noexcept {
        QueueNode* curr = m_front;
        while (curr != nullptr) {
            QueueNode* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        m_front = nullptr;
        m_rear = nullptr;
        m_size = 0;
    }

    std::size_t size() const noexcept { return m_size; }
    bool isEmpty() const noexcept { return m_size == 0; }
    const QueueNode* frontNode() const noexcept { return m_front; }

private:
    QueueNode* m_front;
    QueueNode* m_rear;
    std::size_t m_size;
};

} // namespace i2
