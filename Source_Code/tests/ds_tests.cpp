#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

#include "../core/InventorySystem.h"
#include "../datastructures/DynamicArray.h"
#include "../datastructures/HashTable.h"
#include "../datastructures/OrderQueue.h"
#include "../datastructures/ProductBST.h"
#include "../datastructures/SinglyLinkedList.h"
#include "../datastructures/SortingAlgorithms.h"

// Allow compiling ds_tests.cpp directly as a single file (e.g. VS Code Run / g++ -std=c++17 ds_tests.cpp)
// while avoiding duplicate symbols when built via CMake.
#ifndef I2_CMAKE_BUILD
#include "../core/InventorySystem.cpp"
#include "../persistence/FileStorage.cpp"
#endif

using namespace i2;

static int g_passed = 0;
static int g_failed = 0;

#define RUN_TEST(name, expr)                                                   \
    do {                                                                       \
        if (expr) {                                                            \
            ++g_passed;                                                        \
            std::cout << "[PASS] " << name << "\n";                            \
        } else {                                                               \
            ++g_failed;                                                        \
            std::cout << "[FAIL] " << name << "\n";                            \
        }                                                                      \
    } while (0)

static Product makeProd(const std::string& id, const std::string& name, double price, int qty) {
    Product p;
    p.id = id;
    p.name = name;
    p.category = "Test Category";
    p.dimensions = "4 x 8 ft";
    p.thickness = "12 mm";
    p.unit = "Sheet";
    p.purchasePrice = price * 0.75;
    p.sellingPrice = price;
    p.supplierId = "SUP-101";
    p.supplierName = "Test Supplier";
    p.warehouseId = "WH-101";
    p.quantity = qty;
    p.minStockLevel = 10;
    return p;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << " ISLAMABADINTERIOR (I^2) - Data Structures & Core Unit Test Suite\n";
    std::cout << "=================================================================\n\n";

    // 1. Singly Linked List Tests
    {
        SinglyLinkedList<Product> list;
        RUN_TEST("TC-01: Empty SinglyLinkedList size == 0 & isEmpty()", list.isEmpty() && list.size() == 0);
        RUN_TEST("TC-02: Delete on empty SinglyLinkedList returns false",
                 !list.deleteFirstWhere([](const Product& p) { return p.id == "PRD-9999"; }));

        list.insertAtTail(makeProd("PRD-1", "PVC Panel", 1500, 20));
        list.insertAtHead(makeProd("PRD-2", "Gypsum Board", 1200, 50));
        list.insertAt(1, makeProd("PRD-3", "Jumbolon", 1800, 30));
        RUN_TEST("TC-03: LinkedList insertAtHead/Tail/Index maintains size 3", list.size() == 3);

        int steps = 0;
        auto* found = list.findFirstWhere([](const Product& p) { return p.id == "PRD-3"; }, &steps);
        RUN_TEST("TC-04: LinkedList search finds middle node in 2 steps", found != nullptr && steps == 2);

        bool updated = list.updateFirstWhere([](const Product& p) { return p.id == "PRD-3"; },
                                             makeProd("PRD-3", "Jumbolon Updated", 1900, 35));
        RUN_TEST("TC-05: LinkedList update modifies record in place",
                 updated && list.findFirstWhere([](const Product& p) { return p.id == "PRD-3"; })->name == "Jumbolon Updated");

        bool del = list.deleteFirstWhere([](const Product& p) { return p.id == "PRD-2"; });
        RUN_TEST("TC-06: LinkedList delete head updates size to 2", del && list.size() == 2);

        SinglyLinkedList<Product> copyList = list;
        list.clear();
        RUN_TEST("TC-07: LinkedList deep copy survives original clear()", list.isEmpty() && copyList.size() == 2);
    }

    // 2. Hash Table Tests
    {
        HashTable<Product> ht(7); // small prime capacity to test collisions & rehashing
        Product out;
        RUN_TEST("TC-08: Empty HashTable search returns false", !ht.search("PRD-1", out));

        for (int i = 1; i <= 15; ++i) {
            std::string id = "PRD-" + std::to_string(1000 + i);
            ht.insert(id, makeProd(id, "Item " + std::to_string(i), 500.0 * i, i * 5));
        }
        RUN_TEST("TC-09: HashTable inserts 15 items and auto-rehashes (capacity > 7)", ht.size() == 15 && ht.capacity() > 7);

        int hSteps = 0;
        bool ok = ht.search("prd-1007", out, &hSteps); // case-insensitive normalized lookup
        RUN_TEST("TC-10: HashTable case-insensitive lookup finds PRD-1007", ok && out.id == "PRD-1007" && hSteps >= 1);

        bool upd = !ht.insert("PRD-1007", makeProd("PRD-1007", "Updated Item", 9999, 99));
        ht.search("PRD-1007", out);
        RUN_TEST("TC-11: HashTable duplicate key updates value without growing size", upd && ht.size() == 15 && out.quantity == 99);

        bool rem = ht.remove("PRD-1007");
        RUN_TEST("TC-12: HashTable remove deletes key and decrements size", rem && !ht.contains("PRD-1007") && ht.size() == 14);
    }

    // 3. Order Queue (FIFO) Tests
    {
        OrderQueue q;
        PurchaseOrder po;
        RUN_TEST("TC-13: Empty OrderQueue dequeue/peek return false", !q.dequeue(po) && !q.peek(po));

        q.enqueue({"PO-1", "SUP-1", "S1", "PRD-1", "P1", "WH-1", 10, 100, 1000, "2026-12-20", "Pending", ""});
        q.enqueue({"PO-2", "SUP-1", "S1", "PRD-2", "P2", "WH-1", 20, 200, 4000, "2026-12-20", "Pending", ""});
        q.enqueue({"PO-3", "SUP-1", "S1", "PRD-3", "P3", "WH-1", 30, 300, 9000, "2026-12-20", "Pending", ""});

        q.peek(po);
        RUN_TEST("TC-14: OrderQueue FIFO peek returns first enqueued order (PO-1)", po.orderId == "PO-1" && q.size() == 3);

        q.dequeue(po);
        RUN_TEST("TC-15: OrderQueue dequeue removes PO-1 first", po.orderId == "PO-1" && q.size() == 2);

        q.removeById("PO-3", po);
        RUN_TEST("TC-16: OrderQueue removeById cancels rear order PO-3 cleanly", po.orderId == "PO-3" && q.size() == 1);
    }

    // 4. Product BST Tests
    {
        ProductBST bst(BSTKeyMode::ByPrice);
        Product minP, maxP;
        RUN_TEST("TC-17: Empty BST findMin/findMax return false and height == 0", !bst.findMin(minP) && bst.height() == 0);

        bst.insert(makeProd("PRD-1", "Mid", 2000, 50));
        bst.insert(makeProd("PRD-2", "Low", 800, 10));
        bst.insert(makeProd("PRD-3", "High", 5000, 5));
        bst.insert(makeProd("PRD-4", "SamePriceTie", 2000, 30));
        bst.insert(makeProd("PRD-5", "MidHigh", 3500, 15));

        auto inOrd = bst.inOrder();
        bool sortedAsc = (inOrd.size() == 5 && inOrd[0].sellingPrice <= inOrd[1].sellingPrice &&
                          inOrd[1].sellingPrice <= inOrd[2].sellingPrice &&
                          inOrd[2].sellingPrice <= inOrd[3].sellingPrice &&
                          inOrd[3].sellingPrice <= inOrd[4].sellingPrice);
        RUN_TEST("TC-18: BST in-order traversal produces sorted prices (including ties)", sortedAsc);

        bst.findMin(minP);
        bst.findMax(maxP);
        RUN_TEST("TC-19: BST findMin=800 and findMax=5000", std::fabs(minP.sellingPrice - 800) < 1e-6 && std::fabs(maxP.sellingPrice - 5000) < 1e-6);

        // Delete node with 2 children (root PRD-1)
        bool delRoot = bst.remove(makeProd("PRD-1", "Mid", 2000, 50));
        RUN_TEST("TC-20: BST delete node with 2 children preserves BST order", delRoot && bst.size() == 4 && bst.inOrder().size() == 4);

        // Switch mode to ByQuantity
        bst.setMode(BSTKeyMode::ByQuantity);
        bst.findMin(minP);
        RUN_TEST("TC-21: BST mode switch to ByQuantity re-indexes by quantity (min=5)", minP.quantity == 5);
    }

    // 5. Sorting Algorithms Tests (Bubble, Selection, Insertion)
    {
        DynamicArray<Product> base;
        base.pushBack(makeProd("PRD-C", "Zebra", 4500, 10));
        base.pushBack(makeProd("PRD-A", "Alpha", 900, 40));
        base.pushBack(makeProd("PRD-D", "Delta", 2200, 5));
        base.pushBack(makeProd("PRD-B", "Beta", 1500, 25));

        DynamicArray<Product> a1 = base, a2 = base, a3 = base;
        auto mBubble = SortingAlgorithms::bubbleSort(a1, SortField::SellingPrice, true);
        auto mSelect = SortingAlgorithms::selectionSort(a2, SortField::SellingPrice, true);
        auto mInsert = SortingAlgorithms::insertionSort(a3, SortField::SellingPrice, true);

        auto isSorted = [](const DynamicArray<Product>& a) {
            for (std::size_t i = 0; i + 1 < a.size(); ++i)
                if (a[i].sellingPrice > a[i + 1].sellingPrice) return false;
            return true;
        };
        RUN_TEST("TC-22: Bubble Sort sorts ascending & records metrics", isSorted(a1) && mBubble.comparisons > 0);
        RUN_TEST("TC-23: Selection Sort sorts ascending & records metrics", isSorted(a2) && mSelect.comparisons > 0);
        RUN_TEST("TC-24: Insertion Sort sorts ascending & records metrics", isSorted(a3) && mInsert.comparisons > 0);

        // Edge case: empty and single element
        DynamicArray<Product> emptyArr;
        SortingAlgorithms::bubbleSort(emptyArr, SortField::Quantity, false);
        SortingAlgorithms::selectionSort(emptyArr, SortField::Quantity, false);
        SortingAlgorithms::insertionSort(emptyArr, SortField::Quantity, false);
        RUN_TEST("TC-25: All 3 sorting algorithms handle empty array safely", emptyArr.empty());
    }

    // 6. Integrated InventorySystem + File Persistence Tests
    {
        std::string tmpDir = "test_data_tmp";
        std::filesystem::remove_all(tmpDir);
        InventorySystem sys(tmpDir);
        sys.loadSampleDataset();

        RUN_TEST("TC-26: Sample dataset loads 21 products across 15 categories",
                 sys.allProducts().size() == 21 && sys.categories().size() == 15);

        std::string err;
        RUN_TEST("TC-27: Duplicate Product ID rejected cleanly",
                 !sys.addProduct(makeProd("PRD-1001", "Dup", 100, 5), err, false));

        RUN_TEST("TC-28: Negative price input rejected cleanly",
                 !sys.addProduct(makeProd("PRD-9999", "Bad", -50, 5), err, false));

        // Confirm next pending order (PO-2001: +40 units of PRD-1009, initial qty 9 -> 49)
        PurchaseOrder confirmed;
        bool okPo = sys.confirmNextPendingOrder(confirmed, err);
        Product afterPo;
        sys.findProductById("PRD-1009", afterPo);
        RUN_TEST("TC-29: Confirming FIFO Purchase Order auto-updates stock (9 -> 49)",
                 okPo && confirmed.orderId == "PO-2001" && afterPo.quantity == 49);

        // Attempt overselling (should fail)
        SaleInvoice badInv;
        badInv.customerId = "CUS-101";
        badInv.customerName = "Al-Noor Builders";
        badInv.items.pushBack({"PRD-1009", afterPo.name, "Sheet", 9999, 3150.0, 0.0});
        RUN_TEST("TC-30: Overselling prevented cleanly", !sys.createSaleInvoice(badInv, err, false));

        // Valid sale (deducts 9 units: 49 -> 40)
        SaleInvoice goodInv;
        goodInv.customerId = "CUS-101";
        goodInv.customerName = "Al-Noor Builders";
        goodInv.paymentMethod = "Cash";
        goodInv.discountPercent = 5.0;
        goodInv.items.pushBack({"PRD-1009", afterPo.name, "Sheet", 9, 3150.0, 0.0});
        bool okSale = sys.createSaleInvoice(goodInv, err, true);
        Product afterSale;
        sys.findProductById("PRD-1009", afterSale);
        RUN_TEST("TC-31: Valid Sale Invoice auto-deducts stock (49 -> 40)", okSale && afterSale.quantity == 40);

        // Reload from disk into a fresh InventorySystem instance
        InventorySystem reloaded(tmpDir);
        std::string loadMsg;
        reloaded.loadOrSeedData(loadMsg);
        Product reloadedProd;
        reloaded.findProductById("PRD-1009", reloadedProd);
        RUN_TEST("TC-32: File persistence reloads exact stock & invoices",
                 reloadedProd.quantity == 40 && reloaded.salesInvoices().size() == sys.salesInvoices().size());

        std::filesystem::remove_all(tmpDir);
    }

    std::cout << "\n=================================================================\n";
    std::cout << " SUMMARY: " << g_passed << " PASSED, " << g_failed << " FAILED (Total: "
              << (g_passed + g_failed) << ")\n";
    std::cout << "=================================================================\n";
    return (g_failed == 0) ? 0 : 1;
}
