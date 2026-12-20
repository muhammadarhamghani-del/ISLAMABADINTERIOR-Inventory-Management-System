#pragma once

#include <cmath>
#include <cstddef>
#include <string>
#include "../models/Models.h"
#include "DynamicArray.h"

namespace i2 {

enum class BSTKeyMode {
    ByPrice,
    ByQuantity
};

struct BSTNode {
    Product data;
    BSTNode* left;
    BSTNode* right;

    explicit BSTNode(const Product& p) : data(p), left(nullptr), right(nullptr) {}
};

/**
 * Custom Binary Search Tree (BST) implemented from scratch (no std::set / std::map).
 * Organizes Product records by Selling Price or Available Quantity (with ID tie-breaker).
 *
 * Time Complexities:
 *   - insert:    O(log n) average, O(n) worst-case (skewed tree)
 *   - search:    O(log n) average, O(n) worst-case
 *   - remove:    O(log n) average, O(n) worst-case
 *   - traversals (In-Order, Pre-Order, Post-Order): O(n)
 * Space Complexity: O(n)
 */
class ProductBST {
public:
    explicit ProductBST(BSTKeyMode mode = BSTKeyMode::ByPrice)
        : m_root(nullptr), m_mode(mode), m_size(0) {}

    ProductBST(const ProductBST& other)
        : m_root(nullptr), m_mode(other.m_mode), m_size(other.m_size) {
        m_root = cloneTree(other.m_root);
    }

    ProductBST& operator=(const ProductBST& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        m_mode = other.m_mode;
        m_root = cloneTree(other.m_root);
        m_size = other.m_size;
        return *this;
    }

    ~ProductBST() {
        clear();
    }

    void setMode(BSTKeyMode mode) {
        if (m_mode == mode) {
            return;
        }
        DynamicArray<Product> all = inOrder();
        clear();
        m_mode = mode;
        for (std::size_t i = 0; i < all.size(); ++i) {
            insert(all[i]);
        }
    }

    BSTKeyMode mode() const noexcept { return m_mode; }

    double keyValue(const Product& p) const noexcept {
        return (m_mode == BSTKeyMode::ByPrice)
            ? p.sellingPrice
            : static_cast<double>(p.quantity);
    }

    // Strict weak ordering: primary key (price or quantity), secondary tie-breaker (product ID)
    int compareProducts(const Product& a, const Product& b) const {
        double ka = keyValue(a);
        double kb = keyValue(b);
        if (std::fabs(ka - kb) > 1e-6) {
            return (ka < kb) ? -1 : 1;
        }
        if (a.id < b.id) return -1;
        if (a.id > b.id) return 1;
        return 0;
    }

    void insert(const Product& product) {
        bool inserted = false;
        m_root = insertRec(m_root, product, inserted);
        if (inserted) {
            ++m_size;
        }
    }

    bool remove(const Product& product) {
        bool removed = false;
        m_root = removeRec(m_root, product, removed);
        if (removed) {
            --m_size;
        }
        return removed;
    }

    // Search all products matching an exact key value (e.g. price == 1500 or qty == 20)
    DynamicArray<Product> searchByKeyRange(double minVal, double maxVal, int* outSteps = nullptr) const {
        DynamicArray<Product> result;
        int steps = 0;
        rangeSearchRec(m_root, minVal, maxVal, result, steps);
        if (outSteps) *outSteps = steps;
        return result;
    }

    bool findMin(Product& outProduct) const {
        if (!m_root) return false;
        BSTNode* curr = m_root;
        while (curr->left != nullptr) {
            curr = curr->left;
        }
        outProduct = curr->data;
        return true;
    }

    bool findMax(Product& outProduct) const {
        if (!m_root) return false;
        BSTNode* curr = m_root;
        while (curr->right != nullptr) {
            curr = curr->right;
        }
        outProduct = curr->data;
        return true;
    }

    DynamicArray<Product> inOrder() const {
        DynamicArray<Product> res(m_size);
        inOrderRec(m_root, res);
        return res;
    }

    DynamicArray<Product> preOrder() const {
        DynamicArray<Product> res(m_size);
        preOrderRec(m_root, res);
        return res;
    }

    DynamicArray<Product> postOrder() const {
        DynamicArray<Product> res(m_size);
        postOrderRec(m_root, res);
        return res;
    }

    int height() const {
        return heightRec(m_root);
    }

    void clear() noexcept {
        destroyRec(m_root);
        m_root = nullptr;
        m_size = 0;
    }

    std::size_t size() const noexcept { return m_size; }
    bool isEmpty() const noexcept { return m_size == 0; }
    const BSTNode* root() const noexcept { return m_root; }

private:
    BSTNode* cloneTree(BSTNode* node) const {
        if (!node) return nullptr;
        auto* copy = new BSTNode(node->data);
        copy->left = cloneTree(node->left);
        copy->right = cloneTree(node->right);
        return copy;
    }

    BSTNode* insertRec(BSTNode* node, const Product& product, bool& inserted) {
        if (!node) {
            inserted = true;
            return new BSTNode(product);
        }
        int cmp = compareProducts(product, node->data);
        if (cmp < 0) {
            node->left = insertRec(node->left, product, inserted);
        } else if (cmp > 0) {
            node->right = insertRec(node->right, product, inserted);
        } else {
            node->data = product; // update existing exact match
        }
        return node;
    }

    BSTNode* findMinNode(BSTNode* node) const {
        while (node && node->left) {
            node = node->left;
        }
        return node;
    }

    BSTNode* removeRec(BSTNode* node, const Product& product, bool& removed) {
        if (!node) return nullptr;
        int cmp = compareProducts(product, node->data);
        if (cmp < 0) {
            node->left = removeRec(node->left, product, removed);
        } else if (cmp > 0) {
            node->right = removeRec(node->right, product, removed);
        } else {
            removed = true;
            if (!node->left && !node->right) {
                delete node;
                return nullptr;
            }
            if (!node->left) {
                BSTNode* rightChild = node->right;
                delete node;
                return rightChild;
            }
            if (!node->right) {
                BSTNode* leftChild = node->left;
                delete node;
                return leftChild;
            }
            BSTNode* successor = findMinNode(node->right);
            node->data = successor->data;
            bool dummyRemoved = false;
            node->right = removeRec(node->right, successor->data, dummyRemoved);
        }
        return node;
    }

    void rangeSearchRec(BSTNode* node, double minVal, double maxVal, DynamicArray<Product>& out, int& steps) const {
        if (!node) return;
        ++steps;
        double kv = keyValue(node->data);
        if (kv >= minVal - 1e-6) {
            rangeSearchRec(node->left, minVal, maxVal, out, steps);
        }
        if (kv >= minVal - 1e-6 && kv <= maxVal + 1e-6) {
            out.pushBack(node->data);
        }
        if (kv <= maxVal + 1e-6) {
            rangeSearchRec(node->right, minVal, maxVal, out, steps);
        }
    }

    void inOrderRec(BSTNode* node, DynamicArray<Product>& out) const {
        if (!node) return;
        inOrderRec(node->left, out);
        out.pushBack(node->data);
        inOrderRec(node->right, out);
    }

    void preOrderRec(BSTNode* node, DynamicArray<Product>& out) const {
        if (!node) return;
        out.pushBack(node->data);
        preOrderRec(node->left, out);
        preOrderRec(node->right, out);
    }

    void postOrderRec(BSTNode* node, DynamicArray<Product>& out) const {
        if (!node) return;
        postOrderRec(node->left, out);
        postOrderRec(node->right, out);
        out.pushBack(node->data);
    }

    int heightRec(BSTNode* node) const {
        if (!node) return 0;
        int lh = heightRec(node->left);
        int rh = heightRec(node->right);
        return 1 + (lh > rh ? lh : rh);
    }

    void destroyRec(BSTNode* node) noexcept {
        if (!node) return;
        destroyRec(node->left);
        destroyRec(node->right);
        delete node;
    }

    BSTNode* m_root;
    BSTKeyMode m_mode;
    std::size_t m_size;
};

} // namespace i2
