#pragma once

#include <chrono>
#include <cstddef>
#include <string>
#include "../models/Models.h"
#include "DynamicArray.h"

namespace i2 {

enum class SortField {
    SellingPrice,
    PurchasePrice,
    Quantity,
    Name,
    ID
};

struct SortMetrics {
    std::string algorithmName;
    std::size_t comparisons = 0;
    std::size_t swaps = 0;
    double elapsedMicroseconds = 0.0;
    std::string bestCase;
    std::string averageCase;
    std::string worstCase;
    std::string spaceComplexity;
};

/**
 * Custom Sorting Algorithms implemented from scratch (no std::sort):
 *   1. Bubble Sort (with early-exit optimization)
 *   2. Selection Sort
 *   3. Insertion Sort
 */
class SortingAlgorithms {
public:
    static bool comesBefore(const Product& a, const Product& b, SortField field, bool ascending) {
        int cmp = 0;
        switch (field) {
            case SortField::SellingPrice:
                cmp = (a.sellingPrice < b.sellingPrice) ? -1 : (a.sellingPrice > b.sellingPrice ? 1 : 0);
                break;
            case SortField::PurchasePrice:
                cmp = (a.purchasePrice < b.purchasePrice) ? -1 : (a.purchasePrice > b.purchasePrice ? 1 : 0);
                break;
            case SortField::Quantity:
                cmp = (a.quantity < b.quantity) ? -1 : (a.quantity > b.quantity ? 1 : 0);
                break;
            case SortField::Name:
                cmp = (a.name < b.name) ? -1 : (a.name > b.name ? 1 : 0);
                break;
            case SortField::ID:
                cmp = (a.id < b.id) ? -1 : (a.id > b.id ? 1 : 0);
                break;
        }
        return ascending ? (cmp < 0) : (cmp > 0);
    }

    static SortMetrics bubbleSort(DynamicArray<Product>& arr, SortField field, bool ascending = true) {
        SortMetrics metrics;
        metrics.algorithmName = "Bubble Sort";
        metrics.bestCase = "O(n)";
        metrics.averageCase = "O(n^2)";
        metrics.worstCase = "O(n^2)";
        metrics.spaceComplexity = "O(1)";

        auto start = std::chrono::high_resolution_clock::now();
        std::size_t n = arr.size();
        for (std::size_t i = 0; i + 1 < n; ++i) {
            bool swapped = false;
            for (std::size_t j = 0; j + 1 < n - i; ++j) {
                ++metrics.comparisons;
                if (comesBefore(arr[j + 1], arr[j], field, ascending)) {
                    Product temp = arr[j];
                    arr[j] = arr[j + 1];
                    arr[j + 1] = temp;
                    ++metrics.swaps;
                    swapped = true;
                }
            }
            if (!swapped) {
                break;
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        metrics.elapsedMicroseconds =
            std::chrono::duration<double, std::micro>(end - start).count();
        return metrics;
    }

    static SortMetrics selectionSort(DynamicArray<Product>& arr, SortField field, bool ascending = true) {
        SortMetrics metrics;
        metrics.algorithmName = "Selection Sort";
        metrics.bestCase = "O(n^2)";
        metrics.averageCase = "O(n^2)";
        metrics.worstCase = "O(n^2)";
        metrics.spaceComplexity = "O(1)";

        auto start = std::chrono::high_resolution_clock::now();
        std::size_t n = arr.size();
        for (std::size_t i = 0; i + 1 < n; ++i) {
            std::size_t bestIdx = i;
            for (std::size_t j = i + 1; j < n; ++j) {
                ++metrics.comparisons;
                if (comesBefore(arr[j], arr[bestIdx], field, ascending)) {
                    bestIdx = j;
                }
            }
            if (bestIdx != i) {
                Product temp = arr[i];
                arr[i] = arr[bestIdx];
                arr[bestIdx] = temp;
                ++metrics.swaps;
            }
        }
        auto end = std::chrono::high_resolution_clock::now();
        metrics.elapsedMicroseconds =
            std::chrono::duration<double, std::micro>(end - start).count();
        return metrics;
    }

    static SortMetrics insertionSort(DynamicArray<Product>& arr, SortField field, bool ascending = true) {
        SortMetrics metrics;
        metrics.algorithmName = "Insertion Sort";
        metrics.bestCase = "O(n)";
        metrics.averageCase = "O(n^2)";
        metrics.worstCase = "O(n^2)";
        metrics.spaceComplexity = "O(1)";

        auto start = std::chrono::high_resolution_clock::now();
        std::size_t n = arr.size();
        for (std::size_t i = 1; i < n; ++i) {
            Product key = arr[i];
            std::size_t j = i;
            while (j > 0) {
                ++metrics.comparisons;
                if (comesBefore(key, arr[j - 1], field, ascending)) {
                    arr[j] = arr[j - 1];
                    ++metrics.swaps; // element shift
                    --j;
                } else {
                    break;
                }
            }
            arr[j] = key;
        }
        auto end = std::chrono::high_resolution_clock::now();
        metrics.elapsedMicroseconds =
            std::chrono::duration<double, std::micro>(end - start).count();
        return metrics;
    }
};

} // namespace i2
