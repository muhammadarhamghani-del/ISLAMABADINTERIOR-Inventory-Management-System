#include "InventorySystem.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace i2 {

static std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

static std::string trimCopy(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

InventorySystem::InventorySystem(const std::string& dataDir)
    : m_storage(dataDir), m_productHash(37), m_productBST(BSTKeyMode::ByPrice) {}

std::string InventorySystem::currentDateTimeString() {
    std::time_t t = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string InventorySystem::currentDateString() {
    std::time_t t = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d");
    return oss.str();
}

void InventorySystem::clearAll() {
    m_categories.clear();
    m_products.clear();
    m_productHash.clear();
    m_productBST.clear();
    m_pendingOrders.clear();
    m_warehouses.clear();
    m_suppliers.clear();
    m_customers.clear();
    m_orderHistory.clear();
    m_sales.clear();
    m_stockLogs.clear();
}

bool InventorySystem::loadOrSeedData(std::string& outMessage) {
    if (m_storage.hasSavedData()) {
        std::string err;
        if (m_storage.loadAll(*this, err)) {
            outMessage = "Loaded existing inventory data from " + m_storage.dataDirectory();
            return true;
        }
        outMessage = "Failed to load saved data (" + err + "); loaded sample dataset instead.";
    }
    loadSampleDataset();
    std::string saveErr;
    m_storage.saveAll(*this, saveErr);
    if (outMessage.empty()) {
        outMessage = "Initialized ISLAMABADINTERIOR sample dataset and saved to " + m_storage.dataDirectory();
    }
    return true;
}

bool InventorySystem::saveData(std::string& outError) const {
    return m_storage.saveAll(*this, outError);
}

void InventorySystem::rawAddCategory(const std::string& cat) {
    if (!hasCategory(cat)) {
        m_categories.pushBack(cat);
    }
}

void InventorySystem::rawAddProduct(const Product& p) {
    m_products.insertAtTail(p);
    m_productHash.insert(p.id, p);
    m_productBST.insert(p);
    rawAddCategory(p.category);
}

bool InventorySystem::hasCategory(const std::string& categoryName) const {
    std::string target = toLowerCopy(trimCopy(categoryName));
    for (std::size_t i = 0; i < m_categories.size(); ++i) {
        if (toLowerCopy(m_categories[i]) == target) {
            return true;
        }
    }
    return false;
}

bool InventorySystem::addCategory(const std::string& categoryName, std::string& outError) {
    std::string trimmed = trimCopy(categoryName);
    if (trimmed.empty()) {
        outError = "Category name cannot be empty.";
        return false;
    }
    if (hasCategory(trimmed)) {
        outError = "Category '" + trimmed + "' already exists.";
        return false;
    }
    m_categories.pushBack(trimmed);
    std::string err;
    m_storage.saveAll(*this, err);
    return true;
}

bool InventorySystem::addProduct(const Product& product, std::string& outError, bool autoSave) {
    Product p = product;
    p.id = HashTable<Product>::normalizeKey(trimCopy(p.id));
    p.name = trimCopy(p.name);
    p.category = trimCopy(p.category);

    if (p.id.empty()) {
        outError = "Product ID is required.";
        return false;
    }
    if (p.name.empty()) {
        outError = "Product Name is required.";
        return false;
    }
    if (p.category.empty()) {
        outError = "Product Category is required.";
        return false;
    }
    if (p.purchasePrice < 0.0 || p.sellingPrice < 0.0) {
        outError = "Prices cannot be negative.";
        return false;
    }
    if (p.quantity < 0 || p.minStockLevel < 0) {
        outError = "Quantity and minimum stock level cannot be negative.";
        return false;
    }
    if (m_productHash.contains(p.id)) {
        outError = "Duplicate Product ID '" + p.id + "' already exists.";
        return false;
    }

    if (!hasCategory(p.category)) {
        m_categories.pushBack(p.category);
    }

    m_products.insertAtTail(p);
    m_productHash.insert(p.id, p);
    m_productBST.insert(p);

    if (autoSave) {
        std::string saveErr;
        m_storage.saveAll(*this, saveErr);
    }
    return true;
}

bool InventorySystem::updateProduct(const Product& updated, std::string& outError, bool autoSave) {
    Product p = updated;
    p.id = HashTable<Product>::normalizeKey(trimCopy(p.id));
    p.name = trimCopy(p.name);
    p.category = trimCopy(p.category);

    if (p.id.empty() || p.name.empty()) {
        outError = "Product ID and Name are required.";
        return false;
    }
    if (p.purchasePrice < 0.0 || p.sellingPrice < 0.0 || p.quantity < 0 || p.minStockLevel < 0) {
        outError = "Prices and quantities must be non-negative.";
        return false;
    }

    Product oldProduct;
    if (!m_productHash.search(p.id, oldProduct)) {
        outError = "Product ID '" + p.id + "' not found.";
        return false;
    }

    if (!hasCategory(p.category)) {
        m_categories.pushBack(p.category);
    }

    // Update across all 3 synchronized data structures
    m_productBST.remove(oldProduct);
    m_products.updateFirstWhere([&](const Product& item) { return item.id == p.id; }, p);
    m_productHash.insert(p.id, p);
    m_productBST.insert(p);

    if (autoSave) {
        std::string saveErr;
        m_storage.saveAll(*this, saveErr);
    }
    return true;
}

bool InventorySystem::deleteProduct(const std::string& productId, std::string& outError, bool autoSave) {
    std::string normId = HashTable<Product>::normalizeKey(trimCopy(productId));
    Product existing;
    if (!m_productHash.search(normId, existing)) {
        outError = "Product ID '" + normId + "' does not exist.";
        return false;
    }

    m_products.deleteFirstWhere([&](const Product& item) { return item.id == normId; });
    m_productHash.remove(normId);
    m_productBST.remove(existing);

    if (autoSave) {
        std::string saveErr;
        m_storage.saveAll(*this, saveErr);
    }
    return true;
}

bool InventorySystem::findProductById(const std::string& productId, Product& outProduct,
                                      int* outHashSteps, std::size_t* outBucket) const {
    return m_productHash.search(trimCopy(productId), outProduct, outHashSteps, outBucket);
}

bool InventorySystem::findProductLinear(const std::string& productId, Product& outProduct, int* outListSteps) const {
    std::string norm = HashTable<Product>::normalizeKey(trimCopy(productId));
    const Product* found = m_products.findFirstWhere(
        [&](const Product& p) { return p.id == norm; }, outListSteps);
    if (found) {
        outProduct = *found;
        return true;
    }
    return false;
}

DynamicArray<Product> InventorySystem::allProducts() const {
    return m_products.toArray();
}

DynamicArray<Product> InventorySystem::searchProducts(const std::string& query, const std::string& categoryFilter) const {
    DynamicArray<Product> results;
    std::string q = toLowerCopy(trimCopy(query));
    bool filterByCat = (!categoryFilter.empty() && categoryFilter != "All" && categoryFilter != "All Categories");

    m_products.traverse([&](const Product& p, std::size_t) {
        if (filterByCat && p.category != categoryFilter) {
            return;
        }
        if (q.empty()) {
            results.pushBack(p);
            return;
        }
        if (toLowerCopy(p.id).find(q) != std::string::npos ||
            toLowerCopy(p.name).find(q) != std::string::npos ||
            toLowerCopy(p.category).find(q) != std::string::npos ||
            toLowerCopy(p.supplierName).find(q) != std::string::npos ||
            toLowerCopy(p.dimensions).find(q) != std::string::npos ||
            toLowerCopy(p.warehouseId).find(q) != std::string::npos) {
            results.pushBack(p);
        }
    });
    return results;
}

DynamicArray<Product> InventorySystem::lowStockProducts() const {
    DynamicArray<Product> results;
    m_products.traverse([&](const Product& p, std::size_t) {
        if (p.isLowStock()) {
            results.pushBack(p);
        }
    });
    return results;
}

static std::string nextFormattedId(const std::string& prefix, int maxNum, int width) {
    std::ostringstream oss;
    oss << prefix << "-" << std::setw(width) << std::setfill('0') << (maxNum + 1);
    return oss.str();
}

static int extractTrailingInt(const std::string& id) {
    std::size_t pos = id.find_last_of('-');
    if (pos == std::string::npos || pos + 1 >= id.size()) return 0;
    try {
        return std::stoi(id.substr(pos + 1));
    } catch (...) {
        return 0;
    }
}

std::string InventorySystem::generateNextProductId() const {
    int maxNum = 1000;
    m_products.traverse([&](const Product& p, std::size_t) {
        int n = extractTrailingInt(p.id);
        if (n > maxNum) maxNum = n;
    });
    return nextFormattedId("PRD", maxNum, 4);
}

std::string InventorySystem::generateNextWarehouseId() const {
    int maxNum = 100;
    for (std::size_t i = 0; i < m_warehouses.size(); ++i) {
        int n = extractTrailingInt(m_warehouses[i].id);
        if (n > maxNum) maxNum = n;
    }
    return nextFormattedId("WH", maxNum, 3);
}

std::string InventorySystem::generateNextSupplierId() const {
    int maxNum = 100;
    for (std::size_t i = 0; i < m_suppliers.size(); ++i) {
        int n = extractTrailingInt(m_suppliers[i].id);
        if (n > maxNum) maxNum = n;
    }
    return nextFormattedId("SUP", maxNum, 3);
}

std::string InventorySystem::generateNextCustomerId() const {
    int maxNum = 100;
    for (std::size_t i = 0; i < m_customers.size(); ++i) {
        int n = extractTrailingInt(m_customers[i].id);
        if (n > maxNum) maxNum = n;
    }
    return nextFormattedId("CUS", maxNum, 3);
}

std::string InventorySystem::generateNextOrderId() const {
    int maxNum = 2000;
    auto pending = m_pendingOrders.toArray();
    for (std::size_t i = 0; i < pending.size(); ++i) {
        int n = extractTrailingInt(pending[i].orderId);
        if (n > maxNum) maxNum = n;
    }
    for (std::size_t i = 0; i < m_orderHistory.size(); ++i) {
        int n = extractTrailingInt(m_orderHistory[i].orderId);
        if (n > maxNum) maxNum = n;
    }
    return nextFormattedId("PO", maxNum, 4);
}

std::string InventorySystem::generateNextInvoiceId() const {
    int maxNum = 5000;
    for (std::size_t i = 0; i < m_sales.size(); ++i) {
        int n = extractTrailingInt(m_sales[i].invoiceId);
        if (n > maxNum) maxNum = n;
    }
    return nextFormattedId("INV", maxNum, 4);
}

std::string InventorySystem::generateNextMovementId() const {
    int maxNum = 7000;
    for (std::size_t i = 0; i < m_stockLogs.size(); ++i) {
        int n = extractTrailingInt(m_stockLogs[i].movementId);
        if (n > maxNum) maxNum = n;
    }
    return nextFormattedId("MOV", maxNum, 4);
}

bool InventorySystem::adjustStock(const std::string& productId, int delta, const std::string& movementType,
                                  const std::string& referenceId, const std::string& reason,
                                  std::string& outError, bool autoSave) {
    Product p;
    if (!findProductById(productId, p)) {
        outError = "Product ID '" + productId + "' not found.";
        return false;
    }
    if (delta == 0) {
        outError = "Quantity change cannot be zero.";
        return false;
    }
    int prevQty = p.quantity;
    int newQty = prevQty + delta;
    if (newQty < 0) {
        outError = "Insufficient stock for '" + p.name + "' (available: " + std::to_string(prevQty) + ").";
        return false;
    }

    p.quantity = newQty;
    if (!updateProduct(p, outError, false)) {
        return false;
    }

    StockMovement sm;
    sm.movementId = generateNextMovementId();
    sm.productId = p.id;
    sm.productName = p.name;
    sm.warehouseId = p.warehouseId;
    sm.type = movementType;
    sm.quantityChange = delta;
    sm.previousQty = prevQty;
    sm.newQty = newQty;
    sm.timestamp = currentDateTimeString();
    sm.referenceId = referenceId;
    sm.reason = reason;
    m_stockLogs.pushBack(sm);

    if (autoSave) {
        std::string saveErr;
        m_storage.saveAll(*this, saveErr);
    }
    return true;
}

bool InventorySystem::transferWarehouse(const std::string& productId, const std::string& targetWarehouseId,
                                        const std::string& notes, std::string& outError) {
    Product p;
    if (!findProductById(productId, p)) {
        outError = "Product not found.";
        return false;
    }
    bool whExists = false;
    for (std::size_t i = 0; i < m_warehouses.size(); ++i) {
        if (m_warehouses[i].id == targetWarehouseId) {
            whExists = true;
            break;
        }
    }
    if (!whExists) {
        outError = "Target warehouse '" + targetWarehouseId + "' does not exist.";
        return false;
    }
    std::string oldWh = p.warehouseId;
    if (oldWh == targetWarehouseId) {
        outError = "Product is already assigned to warehouse " + targetWarehouseId + ".";
        return false;
    }

    p.warehouseId = targetWarehouseId;
    if (!updateProduct(p, outError, false)) {
        return false;
    }

    StockMovement sm;
    sm.movementId = generateNextMovementId();
    sm.productId = p.id;
    sm.productName = p.name;
    sm.warehouseId = targetWarehouseId;
    sm.type = "Transfer";
    sm.quantityChange = 0;
    sm.previousQty = p.quantity;
    sm.newQty = p.quantity;
    sm.timestamp = currentDateTimeString();
    sm.referenceId = oldWh + " -> " + targetWarehouseId;
    sm.reason = notes.empty() ? "Warehouse relocation" : notes;
    m_stockLogs.pushBack(sm);

    std::string saveErr;
    m_storage.saveAll(*this, saveErr);
    return true;
}

bool InventorySystem::addWarehouse(const Warehouse& wh, std::string& outError, bool autoSave) {
    Warehouse w = wh;
    w.id = HashTable<Product>::normalizeKey(trimCopy(w.id));
    w.name = trimCopy(w.name);
    if (w.id.empty() || w.name.empty()) {
        outError = "Warehouse ID and Name are required.";
        return false;
    }
    for (std::size_t i = 0; i < m_warehouses.size(); ++i) {
        if (m_warehouses[i].id == w.id) {
            outError = "Warehouse ID '" + w.id + "' already exists.";
            return false;
        }
    }
    m_warehouses.pushBack(w);
    if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
    return true;
}

bool InventorySystem::updateWarehouse(const Warehouse& wh, std::string& outError, bool autoSave) {
    for (std::size_t i = 0; i < m_warehouses.size(); ++i) {
        if (m_warehouses[i].id == wh.id) {
            m_warehouses[i] = wh;
            if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
            return true;
        }
    }
    outError = "Warehouse not found.";
    return false;
}

bool InventorySystem::deleteWarehouse(const std::string& warehouseId, std::string& outError, bool autoSave) {
    for (std::size_t i = 0; i < m_warehouses.size(); ++i) {
        if (m_warehouses[i].id == warehouseId) {
            m_warehouses.removeAt(i);
            if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
            return true;
        }
    }
    outError = "Warehouse not found.";
    return false;
}

int InventorySystem::warehouseUsedUnits(const std::string& warehouseId) const {
    int total = 0;
    m_products.traverse([&](const Product& p, std::size_t) {
        if (p.warehouseId == warehouseId) total += p.quantity;
    });
    return total;
}

double InventorySystem::warehouseStockValue(const std::string& warehouseId) const {
    double val = 0.0;
    m_products.traverse([&](const Product& p, std::size_t) {
        if (p.warehouseId == warehouseId) val += p.stockValue();
    });
    return val;
}

bool InventorySystem::addSupplier(const Supplier& sup, std::string& outError, bool autoSave) {
    Supplier s = sup;
    s.id = HashTable<Product>::normalizeKey(trimCopy(s.id));
    s.name = trimCopy(s.name);
    if (s.id.empty() || s.name.empty()) {
        outError = "Supplier ID and Name are required.";
        return false;
    }
    for (std::size_t i = 0; i < m_suppliers.size(); ++i) {
        if (m_suppliers[i].id == s.id) {
            outError = "Supplier ID '" + s.id + "' already exists.";
            return false;
        }
    }
    m_suppliers.pushBack(s);
    if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
    return true;
}

bool InventorySystem::updateSupplier(const Supplier& sup, std::string& outError, bool autoSave) {
    for (std::size_t i = 0; i < m_suppliers.size(); ++i) {
        if (m_suppliers[i].id == sup.id) {
            m_suppliers[i] = sup;
            if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
            return true;
        }
    }
    outError = "Supplier not found.";
    return false;
}

bool InventorySystem::deleteSupplier(const std::string& supplierId, std::string& outError, bool autoSave) {
    for (std::size_t i = 0; i < m_suppliers.size(); ++i) {
        if (m_suppliers[i].id == supplierId) {
            m_suppliers.removeAt(i);
            if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
            return true;
        }
    }
    outError = "Supplier not found.";
    return false;
}

bool InventorySystem::addCustomer(const Customer& cust, std::string& outError, bool autoSave) {
    Customer c = cust;
    c.id = HashTable<Product>::normalizeKey(trimCopy(c.id));
    c.name = trimCopy(c.name);
    if (c.id.empty() || c.name.empty()) {
        outError = "Customer ID and Name are required.";
        return false;
    }
    for (std::size_t i = 0; i < m_customers.size(); ++i) {
        if (m_customers[i].id == c.id) {
            outError = "Customer ID '" + c.id + "' already exists.";
            return false;
        }
    }
    m_customers.pushBack(c);
    if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
    return true;
}

bool InventorySystem::updateCustomer(const Customer& cust, std::string& outError, bool autoSave) {
    for (std::size_t i = 0; i < m_customers.size(); ++i) {
        if (m_customers[i].id == cust.id) {
            m_customers[i] = cust;
            if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
            return true;
        }
    }
    outError = "Customer not found.";
    return false;
}

bool InventorySystem::deleteCustomer(const std::string& customerId, std::string& outError, bool autoSave) {
    for (std::size_t i = 0; i < m_customers.size(); ++i) {
        if (m_customers[i].id == customerId) {
            m_customers.removeAt(i);
            if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
            return true;
        }
    }
    outError = "Customer not found.";
    return false;
}

bool InventorySystem::createPurchaseOrder(PurchaseOrder order, std::string& outError, bool autoSave) {
    if (order.orderId.empty()) {
        order.orderId = generateNextOrderId();
    }
    if (order.quantity <= 0) {
        outError = "Purchase quantity must be greater than zero.";
        return false;
    }
    if (order.unitCost < 0.0) {
        outError = "Unit cost cannot be negative.";
        return false;
    }
    Product p;
    if (!findProductById(order.productId, p)) {
        outError = "Product ID '" + order.productId + "' not found.";
        return false;
    }
    order.productName = p.name;
    if (order.warehouseId.empty()) order.warehouseId = p.warehouseId;
    if (order.orderDate.empty()) order.orderDate = currentDateString();
    order.totalCost = order.unitCost * static_cast<double>(order.quantity);
    order.status = "Pending";

    m_pendingOrders.enqueue(order);
    if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
    return true;
}

bool InventorySystem::confirmNextPendingOrder(PurchaseOrder& outConfirmed, std::string& outError) {
    if (m_pendingOrders.isEmpty()) {
        outError = "No pending purchase orders in the queue.";
        return false;
    }
    PurchaseOrder po;
    m_pendingOrders.dequeue(po);

    if (!adjustStock(po.productId, po.quantity, "Purchase", po.orderId,
                     "Purchase order received from " + po.supplierName, outError, false)) {
        // Re-enqueue if product was deleted
        m_pendingOrders.enqueue(po);
        return false;
    }

    po.status = "Confirmed";
    m_orderHistory.pushBack(po);
    outConfirmed = po;

    std::string e;
    m_storage.saveAll(*this, e);
    return true;
}

bool InventorySystem::confirmPurchaseOrderById(const std::string& orderId, std::string& outError) {
    PurchaseOrder po;
    if (!m_pendingOrders.removeById(orderId, po)) {
        outError = "Pending order '" + orderId + "' not found in queue.";
        return false;
    }
    if (!adjustStock(po.productId, po.quantity, "Purchase", po.orderId,
                     "Purchase order confirmed from " + po.supplierName, outError, false)) {
        m_pendingOrders.enqueue(po);
        return false;
    }
    po.status = "Confirmed";
    m_orderHistory.pushBack(po);
    std::string e;
    m_storage.saveAll(*this, e);
    return true;
}

bool InventorySystem::cancelPurchaseOrderById(const std::string& orderId, std::string& outError) {
    PurchaseOrder po;
    if (!m_pendingOrders.removeById(orderId, po)) {
        outError = "Pending order '" + orderId + "' not found in queue.";
        return false;
    }
    po.status = "Cancelled";
    m_orderHistory.pushBack(po);
    std::string e;
    m_storage.saveAll(*this, e);
    return true;
}

bool InventorySystem::createSaleInvoice(SaleInvoice invoice, std::string& outError, bool autoSave) {
    if (invoice.items.empty()) {
        outError = "Invoice must contain at least one product item.";
        return false;
    }
    if (invoice.discountPercent < 0.0 || invoice.discountPercent > 100.0) {
        outError = "Discount percent must be between 0 and 100.";
        return false;
    }
    if (invoice.taxPercent < 0.0 || invoice.taxPercent > 100.0) {
        outError = "Tax percent must be between 0 and 100.";
        return false;
    }

    // Validate stock availability for all items first (atomic check)
    for (std::size_t i = 0; i < invoice.items.size(); ++i) {
        const auto& it = invoice.items[i];
        if (it.quantity <= 0) {
            outError = "Item quantity must be positive for " + it.productId;
            return false;
        }
        Product p;
        if (!findProductById(it.productId, p)) {
            outError = "Product " + it.productId + " not found.";
            return false;
        }
        // Check aggregate quantity if the same product appears multiple times
        int requestedTotal = 0;
        for (std::size_t j = 0; j < invoice.items.size(); ++j) {
            if (invoice.items[j].productId == it.productId) {
                requestedTotal += invoice.items[j].quantity;
            }
        }
        if (requestedTotal > p.quantity) {
            outError = "Insufficient stock for '" + p.name + "'. Requested: " +
                       std::to_string(requestedTotal) + ", Available: " + std::to_string(p.quantity);
            return false;
        }
    }

    if (invoice.invoiceId.empty()) {
        invoice.invoiceId = generateNextInvoiceId();
    }
    if (invoice.invoiceDate.empty()) {
        invoice.invoiceDate = currentDateString();
    }

    double subtotal = 0.0;
    for (std::size_t i = 0; i < invoice.items.size(); ++i) {
        auto& it = invoice.items[i];
        it.lineTotal = it.unitPrice * static_cast<double>(it.quantity);
        subtotal += it.lineTotal;
    }
    invoice.subtotal = subtotal;
    double afterDiscount = subtotal * (1.0 - invoice.discountPercent / 100.0);
    invoice.grandTotal = afterDiscount * (1.0 + invoice.taxPercent / 100.0);

    // Deduct inventory for each sold item
    for (std::size_t i = 0; i < invoice.items.size(); ++i) {
        const auto& it = invoice.items[i];
        std::string adjErr;
        adjustStock(it.productId, -it.quantity, "Sale", invoice.invoiceId,
                    "Sold to " + invoice.customerName, adjErr, false);
    }

    m_sales.pushBack(invoice);
    if (autoSave) { std::string e; m_storage.saveAll(*this, e); }
    return true;
}

std::string InventorySystem::formatInvoiceText(const SaleInvoice& inv) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "====================================================================\n";
    oss << "                    ISLAMABADINTERIOR (I^2)                         \n";
    oss << "        Premium Interior Materials & Warehouse Solutions            \n";
    oss << "              G-11 Markaz, Islamabad | +92-51-2361400               \n";
    oss << "====================================================================\n";
    oss << "Invoice ID : " << inv.invoiceId << "\n";
    oss << "Date       : " << inv.invoiceDate << "\n";
    oss << "Customer   : " << inv.customerName << " (" << inv.customerId << ")\n";
    oss << "Payment    : " << inv.paymentMethod << "\n";
    oss << "--------------------------------------------------------------------\n";
    oss << std::left << std::setw(10) << "ID"
        << std::setw(28) << "Product"
        << std::right << std::setw(6) << "Qty"
        << std::setw(12) << "Rate(PKR)"
        << std::setw(12) << "Total(PKR)" << "\n";
    oss << "--------------------------------------------------------------------\n";
    for (std::size_t i = 0; i < inv.items.size(); ++i) {
        const auto& it = inv.items[i];
        std::string shortName = it.productName.size() > 26 ? it.productName.substr(0, 26) : it.productName;
        oss << std::left << std::setw(10) << it.productId
            << std::setw(28) << shortName
            << std::right << std::setw(6) << it.quantity
            << std::setw(12) << it.unitPrice
            << std::setw(12) << it.lineTotal << "\n";
    }
    oss << "--------------------------------------------------------------------\n";
    oss << std::right << std::setw(56) << "Subtotal: PKR " << std::setw(12) << inv.subtotal << "\n";
    oss << std::right << std::setw(56) << ("Discount (" + std::to_string(static_cast<int>(inv.discountPercent)) + "%): -PKR ")
        << std::setw(12) << (inv.subtotal * inv.discountPercent / 100.0) << "\n";
    double afterDisc = inv.subtotal * (1.0 - inv.discountPercent / 100.0);
    oss << std::right << std::setw(56) << ("Tax (" + std::to_string(static_cast<int>(inv.taxPercent)) + "%): +PKR ")
        << std::setw(12) << (afterDisc * inv.taxPercent / 100.0) << "\n";
    oss << "====================================================================\n";
    oss << std::right << std::setw(56) << "GRAND TOTAL: PKR " << std::setw(12) << inv.grandTotal << "\n";
    oss << "====================================================================\n";
    if (!inv.notes.empty()) {
        oss << "Notes: " << inv.notes << "\n";
    }
    oss << "Thank you for choosing ISLAMABADINTERIOR (I^2)!\n";
    return oss.str();
}

DashboardStats InventorySystem::computeDashboardStats() const {
    DashboardStats st;
    st.totalProducts = static_cast<int>(m_products.size());
    st.totalCategories = static_cast<int>(m_categories.size());
    st.totalSuppliers = static_cast<int>(m_suppliers.size());
    st.totalCustomers = static_cast<int>(m_customers.size());
    st.totalWarehouses = static_cast<int>(m_warehouses.size());
    st.pendingPurchaseOrders = static_cast<int>(m_pendingOrders.size());
    st.totalSalesInvoices = static_cast<int>(m_sales.size());

    m_products.traverse([&](const Product& p, std::size_t) {
        st.totalUnitsInStock += p.quantity;
        st.totalInventoryCostValue += p.stockValue();
        st.totalInventoryRetailValue += p.retailValue();
        if (p.isOutOfStock()) {
            ++st.outOfStockCount;
        }
        if (p.isLowStock()) {
            ++st.lowStockCount;
        }
    });

    for (std::size_t i = 0; i < m_sales.size(); ++i) {
        st.totalSalesRevenue += m_sales[i].grandTotal;
    }
    for (std::size_t i = 0; i < m_orderHistory.size(); ++i) {
        if (m_orderHistory[i].status == "Confirmed") {
            st.totalPurchaseSpend += m_orderHistory[i].totalCost;
        }
    }
    return st;
}

void InventorySystem::loadSampleDataset() {
    clearAll();

    // Default 15 required interior product categories
    const char* defaultCats[] = {
        "PVC / WPC / Solid Wall Panels",
        "Jumbolon Sheets",
        "Gypsum Boards",
        "Gypsum Ceiling Materials",
        "PVC Ceilings",
        "Cement Boards",
        "Thermopore Sheets",
        "Wallpapers & Fabric Wallpapers",
        "PU Stone",
        "PVC Doors",
        "Artificial Grass",
        "Wooden & Vinyl Flooring",
        "UV Sheets",
        "Formica Sheets",
        "Ceiling Accessories"
    };
    for (const char* cat : defaultCats) {
        m_categories.pushBack(cat);
    }

    // Warehouses in Islamabad & Rawalpindi
    m_warehouses.pushBack({"WH-101", "G-11 Flagship Showroom", "G-11 Markaz, Islamabad", "Muhammad Arham Ghani", 4000, "Display stock and fast-moving interior items"});
    m_warehouses.pushBack({"WH-102", "I-9 Industrial Warehouse", "Sector I-9/3, Islamabad", "Sharjeel Ahmad", 12000, "Bulk gypsum, cement boards, jumbolon, and flooring pallets"});
    m_warehouses.pushBack({"WH-103", "Rawalpindi Main Godown", "Faizabad Industrial Link, Rawalpindi", "Aymal Khan", 8000, "PVC doors, panels, artificial grass rolls, and ceiling accessories"});

    // Suppliers
    m_suppliers.pushBack({"SUP-101", "Capital Polymer Industries", "Tariq Mahmood", "+92-300-5112233", "sales@capitalpolymer.pk", "Islamabad", "PVC / WPC / Solid Wall Panels, PVC Ceilings, PVC Doors"});
    m_suppliers.pushBack({"SUP-102", "Diamond Insulation & Foam", "Kamran Qureshi", "+92-321-5448899", "orders@diamondfoam.pk", "Lahore", "Jumbolon Sheets, Thermopore Sheets"});
    m_suppliers.pushBack({"SUP-103", "Margalla Gypsum & Boards", "Salman Raza", "+92-333-5209911", "info@margallagypsum.pk", "Rawalpindi", "Gypsum Boards, Gypsum Ceiling Materials, Cement Boards, Ceiling Accessories"});
    m_suppliers.pushBack({"SUP-104", "DecorCraft Imports", "Nadia Siddiqui", "+92-345-8821100", "imports@decorcraft.pk", "Karachi", "Wallpapers & Fabric Wallpapers, PU Stone, UV Sheets, Formica Sheets"});
    m_suppliers.pushBack({"SUP-105", "GreenTurf & Floor Masters", "Bilal Cheema", "+92-301-7765544", "trade@floormasters.pk", "Islamabad", "Artificial Grass, Wooden & Vinyl Flooring"});

    // Customers
    m_customers.pushBack({"CUS-101", "Al-Noor Builders & Developers", "+92-300-8501122", "procurement@alnoorbuilders.pk", "DHA Phase 2, Islamabad", "Contractor"});
    m_customers.pushBack({"CUS-102", "Studio Aaraish Interiors", "+92-321-5190088", "design@studioaaraish.pk", "F-7 Markaz, Islamabad", "Interior Designer"});
    m_customers.pushBack({"CUS-103", "Engr. Hamza Farooq", "+92-334-5523344", "hamza.farooq@gmail.com", "Bahria Town Phase 7, Rawalpindi", "Retail"});
    m_customers.pushBack({"CUS-104", "Capital Commercial Plazas", "+92-312-9004411", "admin@capitalplazas.pk", "Blue Area, Islamabad", "Wholesale"});

    // 22 realistic products spanning ALL 15 required interior product lines
    Product seedProducts[] = {
        {"PRD-1001", "WPC Fluted Wall Panel - Walnut", "PVC / WPC / Solid Wall Panels", "6 in x 9.5 ft", "24 mm", "Panel", 1450.0, 1950.0, "SUP-101", "Capital Polymer Industries", "WH-101", 85, 20},
        {"PRD-1002", "PVC Marble Wall Panel - Calacatta", "PVC / WPC / Solid Wall Panels", "4 x 8 ft", "3 mm", "Sheet", 2100.0, 2750.0, "SUP-101", "Capital Polymer Industries", "WH-101", 42, 15},
        {"PRD-1003", "Solid Wood Ribbed Wall Panel", "PVC / WPC / Solid Wall Panels", "1 x 8 ft", "18 mm", "Panel", 2800.0, 3600.0, "SUP-101", "Capital Polymer Industries", "WH-101", 12, 15},
        {"PRD-1004", "Jumbolon Thermal Insulation Sheet 1\"", "Jumbolon Sheets", "4 x 8 ft", "25 mm (1 in)", "Sheet", 1150.0, 1480.0, "SUP-102", "Diamond Insulation & Foam", "WH-102", 140, 30},
        {"PRD-1005", "Jumbolon Thermal Insulation Sheet 2\"", "Jumbolon Sheets", "4 x 8 ft", "50 mm (2 in)", "Sheet", 2200.0, 2750.0, "SUP-102", "Diamond Insulation & Foam", "WH-102", 65, 25},
        {"PRD-1006", "Standard Gypsum Board (Moisture Resistant)", "Gypsum Boards", "4 x 8 ft", "12.5 mm", "Sheet", 1350.0, 1750.0, "SUP-103", "Margalla Gypsum & Boards", "WH-102", 110, 30},
        {"PRD-1007", "Gypsum Ceiling Tiles - Perforated Acoustic", "Gypsum Ceiling Materials", "2 x 2 ft", "9.5 mm", "Box (10 pcs)", 3100.0, 3950.0, "SUP-103", "Margalla Gypsum & Boards", "WH-102", 48, 15},
        {"PRD-1008", "PVC False Ceiling Panel - Gloss White", "PVC Ceilings", "10 in x 10 ft", "8 mm", "Panel", 480.0, 680.0, "SUP-101", "Capital Polymer Industries", "WH-103", 210, 40},
        {"PRD-1009", "Fiber Cement Board - Exterior Grade", "Cement Boards", "4 x 8 ft", "12 mm", "Sheet", 2450.0, 3150.0, "SUP-103", "Margalla Gypsum & Boards", "WH-102", 9, 20},
        {"PRD-1010", "High-Density Thermopore Sheet", "Thermopore Sheets", "4 x 8 ft", "38 mm (1.5 in)", "Sheet", 620.0, 850.0, "SUP-102", "Diamond Insulation & Foam", "WH-102", 95, 25},
        {"PRD-1011", "3D Textured Vinyl Wallpaper - Gold Damask", "Wallpapers & Fabric Wallpapers", "21 in x 33 ft", "0.45 mm", "Roll", 2300.0, 3200.0, "SUP-104", "DecorCraft Imports", "WH-101", 34, 10},
        {"PRD-1012", "Luxury Silk Fabric Wallpaper - Charcoal", "Wallpapers & Fabric Wallpapers", "42 in x 33 ft", "0.8 mm", "Roll", 5400.0, 7200.0, "SUP-104", "DecorCraft Imports", "WH-101", 6, 10},
        {"PRD-1013", "PU Faux Stone Panel - Slate Charcoal", "PU Stone", "2 x 4 ft", "30 mm", "Panel", 2900.0, 3850.0, "SUP-104", "DecorCraft Imports", "WH-101", 28, 12},
        {"PRD-1014", "Heavy-Duty Solid PVC Door with Frame", "PVC Doors", "30 x 80 in", "35 mm", "Door Set", 8500.0, 11200.0, "SUP-101", "Capital Polymer Industries", "WH-103", 18, 8},
        {"PRD-1015", "Premium Artificial Grass Turf 35mm", "Artificial Grass", "6.5 x 82 ft Roll", "35 mm Pile", "Sq.Ft", 145.0, 210.0, "SUP-105", "GreenTurf & Floor Masters", "WH-103", 620, 150},
        {"PRD-1016", "AC4 Oak Laminate Wooden Flooring", "Wooden & Vinyl Flooring", "48 x 7.5 in", "8 mm", "Box (20 sqft)", 3900.0, 4950.0, "SUP-105", "GreenTurf & Floor Masters", "WH-102", 52, 15},
        {"PRD-1017", "Waterproof SPC Vinyl Plank Flooring", "Wooden & Vinyl Flooring", "48 x 7 in", "5 mm", "Box (22 sqft)", 4600.0, 5800.0, "SUP-105", "GreenTurf & Floor Masters", "WH-102", 7, 15},
        {"PRD-1018", "High-Gloss UV Marble Sheet - Nero Gold", "UV Sheets", "4 x 8 ft", "3.2 mm", "Sheet", 3400.0, 4500.0, "SUP-104", "DecorCraft Imports", "WH-101", 31, 12},
        {"PRD-1019", "Matte Textured Formica Laminate Sheet", "Formica Sheets", "4 x 8 ft", "1.0 mm", "Sheet", 1850.0, 2450.0, "SUP-104", "DecorCraft Imports", "WH-101", 58, 20},
        {"PRD-1020", "Galvanized Ceiling T-Grid & Main Runner Kit", "Ceiling Accessories", "12 ft Rail", "0.4 mm GI", "Kit", 1650.0, 2200.0, "SUP-103", "Margalla Gypsum & Boards", "WH-103", 74, 20},
        {"PRD-1021", "Gypsum Joint Tape & Drywall Screw Pack", "Ceiling Accessories", "90 m Roll", "Standard", "Pack", 520.0, 750.0, "SUP-103", "Margalla Gypsum & Boards", "WH-103", 0, 15}
    };

    for (const auto& p : seedProducts) {
        rawAddProduct(p);
    }

    // Seed Pending Purchase Orders in the FIFO Queue
    m_pendingOrders.enqueue({"PO-2001", "SUP-103", "Margalla Gypsum & Boards", "PRD-1009", "Fiber Cement Board - Exterior Grade", "WH-102", 40, 2450.0, 98000.0, "2026-12-18", "Pending", "Urgent restock for DHA project"});
    m_pendingOrders.enqueue({"PO-2002", "SUP-104", "DecorCraft Imports", "PRD-1012", "Luxury Silk Fabric Wallpaper - Charcoal", "WH-101", 20, 5400.0, 108000.0, "2026-12-19", "Pending", "Replenish low-stock fabric rolls"});
    m_pendingOrders.enqueue({"PO-2003", "SUP-103", "Margalla Gypsum & Boards", "PRD-1021", "Gypsum Joint Tape & Drywall Screw Pack", "WH-103", 50, 520.0, 26000.0, "2026-12-20", "Pending", "Out-of-stock ceiling accessories"});

    // Seed Confirmed Purchase History
    m_orderHistory.pushBack({"PO-1998", "SUP-101", "Capital Polymer Industries", "PRD-1001", "WPC Fluted Wall Panel - Walnut", "WH-101", 60, 1450.0, 87000.0, "2026-12-10", "Confirmed", "Initial showroom batch"});
    m_orderHistory.pushBack({"PO-1999", "SUP-102", "Diamond Insulation & Foam", "PRD-1004", "Jumbolon Thermal Insulation Sheet 1\"", "WH-102", 100, 1150.0, 115000.0, "2026-12-12", "Confirmed", "Winter roof insulation stock"});

    // Seed Sample Sales Invoices
    {
        SaleInvoice inv1;
        inv1.invoiceId = "INV-5001";
        inv1.customerId = "CUS-101";
        inv1.customerName = "Al-Noor Builders & Developers";
        inv1.invoiceDate = "2026-12-14";
        inv1.items.pushBack({"PRD-1001", "WPC Fluted Wall Panel - Walnut", "Panel", 20, 1950.0, 39000.0});
        inv1.items.pushBack({"PRD-1006", "Standard Gypsum Board (Moisture Resistant)", "Sheet", 30, 1750.0, 52500.0});
        inv1.subtotal = 91500.0;
        inv1.discountPercent = 5.0;
        inv1.taxPercent = 0.0;
        inv1.grandTotal = 86925.0;
        inv1.paymentMethod = "Bank Transfer";
        inv1.notes = "Delivered to DHA Phase 2 site";
        m_sales.pushBack(inv1);
    }
    {
        SaleInvoice inv2;
        inv2.invoiceId = "INV-5002";
        inv2.customerId = "CUS-102";
        inv2.customerName = "Studio Aaraish Interiors";
        inv2.invoiceDate = "2026-12-17";
        inv2.items.pushBack({"PRD-1013", "PU Faux Stone Panel - Slate Charcoal", "Panel", 12, 3850.0, 46200.0});
        inv2.items.pushBack({"PRD-1018", "High-Gloss UV Marble Sheet - Nero Gold", "Sheet", 10, 4500.0, 45000.0});
        inv2.subtotal = 91200.0;
        inv2.discountPercent = 2.0;
        inv2.taxPercent = 0.0;
        inv2.grandTotal = 89376.0;
        inv2.paymentMethod = "Cash";
        inv2.notes = "Feature wall package - F-7 residence";
        m_sales.pushBack(inv2);
    }

    // Seed Stock Movements
    m_stockLogs.pushBack({"MOV-7001", "PRD-1001", "WPC Fluted Wall Panel - Walnut", "WH-101", "Purchase", 60, 45, 105, "2026-12-10 11:20:00", "PO-1998", "Initial showroom batch"});
    m_stockLogs.pushBack({"MOV-7002", "PRD-1001", "WPC Fluted Wall Panel - Walnut", "WH-101", "Sale", -20, 105, 85, "2026-12-14 15:40:00", "INV-5001", "Sold to Al-Noor Builders & Developers"});
    m_stockLogs.pushBack({"MOV-7003", "PRD-1013", "PU Faux Stone Panel - Slate Charcoal", "WH-101", "Sale", -12, 40, 28, "2026-12-17 13:15:00", "INV-5002", "Sold to Studio Aaraish Interiors"});
}

} // namespace i2
