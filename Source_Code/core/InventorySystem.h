#pragma once

#include <string>
#include "../datastructures/DynamicArray.h"
#include "../datastructures/HashTable.h"
#include "../datastructures/OrderQueue.h"
#include "../datastructures/ProductBST.h"
#include "../datastructures/SinglyLinkedList.h"
#include "../datastructures/SortingAlgorithms.h"
#include "../models/Models.h"
#include "../persistence/FileStorage.h"

namespace i2 {

struct DashboardStats {
    int totalProducts = 0;
    int totalCategories = 0;
    int totalUnitsInStock = 0;
    double totalInventoryCostValue = 0.0;
    double totalInventoryRetailValue = 0.0;
    int lowStockCount = 0;
    int outOfStockCount = 0;
    int totalSuppliers = 0;
    int totalCustomers = 0;
    int totalWarehouses = 0;
    int pendingPurchaseOrders = 0;
    int totalSalesInvoices = 0;
    double totalSalesRevenue = 0.0;
    double totalPurchaseSpend = 0.0;
};

/**
 * Central domain controller integrating all custom Data Structures:
 *   - SinglyLinkedList<Product>  (master product list)
 *   - HashTable<Product>         (O(1) average lookup by Product ID)
 *   - OrderQueue                 (FIFO pending purchase orders)
 *   - ProductBST                 (sorted organization by Price or Quantity)
 *   - SortingAlgorithms          (Bubble, Selection, Insertion Sort)
 */
class InventorySystem {
public:
    explicit InventorySystem(const std::string& dataDir = "Data");

    // Persistence
    bool loadOrSeedData(std::string& outMessage);
    bool saveData(std::string& outError) const;
    void loadSampleDataset();
    void clearAll();
    std::string dataDirectory() const { return m_storage.dataDirectory(); }

    // Categories
    const DynamicArray<std::string>& categories() const { return m_categories; }
    bool addCategory(const std::string& categoryName, std::string& outError);
    bool hasCategory(const std::string& categoryName) const;

    // Product CRUD (synchronized across LinkedList, HashTable, and BST)
    bool addProduct(const Product& product, std::string& outError, bool autoSave = true);
    bool updateProduct(const Product& updated, std::string& outError, bool autoSave = true);
    bool deleteProduct(const std::string& productId, std::string& outError, bool autoSave = true);
    bool findProductById(const std::string& productId, Product& outProduct,
                         int* outHashSteps = nullptr, std::size_t* outBucket = nullptr) const;
    bool findProductLinear(const std::string& productId, Product& outProduct, int* outListSteps = nullptr) const;
    DynamicArray<Product> allProducts() const;
    DynamicArray<Product> searchProducts(const std::string& query, const std::string& categoryFilter = "All") const;
    DynamicArray<Product> lowStockProducts() const;
    std::string generateNextProductId() const;

    // Stock / Inventory Operations
    bool adjustStock(const std::string& productId, int delta, const std::string& movementType,
                     const std::string& referenceId, const std::string& reason,
                     std::string& outError, bool autoSave = true);
    bool transferWarehouse(const std::string& productId, const std::string& targetWarehouseId,
                           const std::string& notes, std::string& outError);
    const DynamicArray<StockMovement>& stockMovements() const { return m_stockLogs; }

    // Warehouses
    const DynamicArray<Warehouse>& warehouses() const { return m_warehouses; }
    bool addWarehouse(const Warehouse& wh, std::string& outError, bool autoSave = true);
    bool updateWarehouse(const Warehouse& wh, std::string& outError, bool autoSave = true);
    bool deleteWarehouse(const std::string& warehouseId, std::string& outError, bool autoSave = true);
    std::string generateNextWarehouseId() const;
    int warehouseUsedUnits(const std::string& warehouseId) const;
    double warehouseStockValue(const std::string& warehouseId) const;

    // Suppliers
    const DynamicArray<Supplier>& suppliers() const { return m_suppliers; }
    bool addSupplier(const Supplier& sup, std::string& outError, bool autoSave = true);
    bool updateSupplier(const Supplier& sup, std::string& outError, bool autoSave = true);
    bool deleteSupplier(const std::string& supplierId, std::string& outError, bool autoSave = true);
    std::string generateNextSupplierId() const;

    // Customers
    const DynamicArray<Customer>& customers() const { return m_customers; }
    bool addCustomer(const Customer& cust, std::string& outError, bool autoSave = true);
    bool updateCustomer(const Customer& cust, std::string& outError, bool autoSave = true);
    bool deleteCustomer(const std::string& customerId, std::string& outError, bool autoSave = true);
    std::string generateNextCustomerId() const;

    // Purchases & Pending Orders Queue (FIFO)
    bool createPurchaseOrder(PurchaseOrder order, std::string& outError, bool autoSave = true);
    bool confirmNextPendingOrder(PurchaseOrder& outConfirmed, std::string& outError);
    bool confirmPurchaseOrderById(const std::string& orderId, std::string& outError);
    bool cancelPurchaseOrderById(const std::string& orderId, std::string& outError);
    DynamicArray<PurchaseOrder> pendingOrders() const { return m_pendingOrders.toArray(); }
    const DynamicArray<PurchaseOrder>& orderHistory() const { return m_orderHistory; }
    std::string generateNextOrderId() const;

    // Sales & Invoices
    bool createSaleInvoice(SaleInvoice invoice, std::string& outError, bool autoSave = true);
    const DynamicArray<SaleInvoice>& salesInvoices() const { return m_sales; }
    std::string generateNextInvoiceId() const;
    std::string formatInvoiceText(const SaleInvoice& inv) const;

    // Analytics & Dashboard
    DashboardStats computeDashboardStats() const;

    // Direct read-only access to core Data Structures for GUI DS Demonstration
    const SinglyLinkedList<Product>& productLinkedList() const { return m_products; }
    const HashTable<Product>& productHashTable() const { return m_productHash; }
    const OrderQueue& pendingOrderQueue() const { return m_pendingOrders; }
    const ProductBST& productBST() const { return m_productBST; }
    void setBSTMode(BSTKeyMode mode) { m_productBST.setMode(mode); }

    // Internal loaders used by FileStorage
    void rawAddCategory(const std::string& cat);
    void rawAddWarehouse(const Warehouse& wh) { m_warehouses.pushBack(wh); }
    void rawAddSupplier(const Supplier& sup) { m_suppliers.pushBack(sup); }
    void rawAddCustomer(const Customer& cust) { m_customers.pushBack(cust); }
    void rawAddProduct(const Product& p);
    void rawAddPendingOrder(const PurchaseOrder& po) { m_pendingOrders.enqueue(po); }
    void rawAddOrderHistory(const PurchaseOrder& po) { m_orderHistory.pushBack(po); }
    void rawAddSaleInvoice(const SaleInvoice& inv) { m_sales.pushBack(inv); }
    void rawAddStockMovement(const StockMovement& sm) { m_stockLogs.pushBack(sm); }

    static std::string currentDateTimeString();
    static std::string currentDateString();

private:
    std::string generateNextMovementId() const;

    FileStorage m_storage;
    DynamicArray<std::string> m_categories;
    SinglyLinkedList<Product> m_products;
    HashTable<Product> m_productHash;
    ProductBST m_productBST;
    OrderQueue m_pendingOrders;

    DynamicArray<Warehouse> m_warehouses;
    DynamicArray<Supplier> m_suppliers;
    DynamicArray<Customer> m_customers;
    DynamicArray<PurchaseOrder> m_orderHistory;
    DynamicArray<SaleInvoice> m_sales;
    DynamicArray<StockMovement> m_stockLogs;
};

} // namespace i2
