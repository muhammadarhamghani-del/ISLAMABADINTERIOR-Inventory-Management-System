#include "FileStorage.h"
#include "../core/InventorySystem.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace i2 {

FileStorage::FileStorage(const std::string& dataDir) : m_dataDir(dataDir) {}

void FileStorage::setDataDirectory(const std::string& dataDir) {
    m_dataDir = dataDir;
}

std::string FileStorage::escapeCsv(const std::string& field) {
    bool needsQuotes = false;
    for (char c : field) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return field;
    }
    std::string out = "\"";
    for (char c : field) {
        if (c == '"') {
            out += "\"\"";
        } else {
            out.push_back(c);
        }
    }
    out.push_back('"');
    return out;
}

DynamicArray<std::string> FileStorage::parseCsvLine(const std::string& line) {
    DynamicArray<std::string> fields;
    std::string current;
    bool inQuotes = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(c);
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                fields.pushBack(current);
                current.clear();
            } else if (c != '\r') {
                current.push_back(c);
            }
        }
    }
    fields.pushBack(current);
    return fields;
}

bool FileStorage::hasSavedData() const {
    return fs::exists(fs::path(m_dataDir) / "products.csv");
}

static double safeToDouble(const std::string& s, double fallback = 0.0) {
    try {
        return s.empty() ? fallback : std::stod(s);
    } catch (...) {
        return fallback;
    }
}

static int safeToInt(const std::string& s, int fallback = 0) {
    try {
        return s.empty() ? fallback : std::stoi(s);
    } catch (...) {
        return fallback;
    }
}

bool FileStorage::saveAll(const InventorySystem& system, std::string& outError) const {
    try {
        fs::create_directories(m_dataDir);

        // 1. Categories
        {
            std::ofstream f(fs::path(m_dataDir) / "categories.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open categories.csv for writing."; return false; }
            f << "category\n";
            const auto& cats = system.categories();
            for (std::size_t i = 0; i < cats.size(); ++i) {
                f << escapeCsv(cats[i]) << "\n";
            }
        }

        // 2. Warehouses
        {
            std::ofstream f(fs::path(m_dataDir) / "warehouses.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open warehouses.csv for writing."; return false; }
            f << "id,name,location,manager,capacityUnits,notes\n";
            const auto& list = system.warehouses();
            for (std::size_t i = 0; i < list.size(); ++i) {
                const auto& w = list[i];
                f << escapeCsv(w.id) << "," << escapeCsv(w.name) << ","
                  << escapeCsv(w.location) << "," << escapeCsv(w.manager) << ","
                  << w.capacityUnits << "," << escapeCsv(w.notes) << "\n";
            }
        }

        // 3. Suppliers
        {
            std::ofstream f(fs::path(m_dataDir) / "suppliers.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open suppliers.csv for writing."; return false; }
            f << "id,name,contactPerson,phone,email,city,categoriesSupplied\n";
            const auto& list = system.suppliers();
            for (std::size_t i = 0; i < list.size(); ++i) {
                const auto& s = list[i];
                f << escapeCsv(s.id) << "," << escapeCsv(s.name) << ","
                  << escapeCsv(s.contactPerson) << "," << escapeCsv(s.phone) << ","
                  << escapeCsv(s.email) << "," << escapeCsv(s.city) << ","
                  << escapeCsv(s.categoriesSupplied) << "\n";
            }
        }

        // 4. Customers
        {
            std::ofstream f(fs::path(m_dataDir) / "customers.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open customers.csv for writing."; return false; }
            f << "id,name,phone,email,address,customerType\n";
            const auto& list = system.customers();
            for (std::size_t i = 0; i < list.size(); ++i) {
                const auto& c = list[i];
                f << escapeCsv(c.id) << "," << escapeCsv(c.name) << ","
                  << escapeCsv(c.phone) << "," << escapeCsv(c.email) << ","
                  << escapeCsv(c.address) << "," << escapeCsv(c.customerType) << "\n";
            }
        }

        // 5. Products
        {
            std::ofstream f(fs::path(m_dataDir) / "products.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open products.csv for writing."; return false; }
            f << "id,name,category,dimensions,thickness,unit,purchasePrice,sellingPrice,supplierId,supplierName,warehouseId,quantity,minStockLevel\n";
            auto list = system.allProducts();
            f << std::fixed << std::setprecision(2);
            for (std::size_t i = 0; i < list.size(); ++i) {
                const auto& p = list[i];
                f << escapeCsv(p.id) << "," << escapeCsv(p.name) << ","
                  << escapeCsv(p.category) << "," << escapeCsv(p.dimensions) << ","
                  << escapeCsv(p.thickness) << "," << escapeCsv(p.unit) << ","
                  << p.purchasePrice << "," << p.sellingPrice << ","
                  << escapeCsv(p.supplierId) << "," << escapeCsv(p.supplierName) << ","
                  << escapeCsv(p.warehouseId) << "," << p.quantity << ","
                  << p.minStockLevel << "\n";
            }
        }

        // 6. Purchase Orders (Pending + History)
        {
            std::ofstream f(fs::path(m_dataDir) / "purchases.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open purchases.csv for writing."; return false; }
            f << "orderId,supplierId,supplierName,productId,productName,warehouseId,quantity,unitCost,totalCost,orderDate,status,notes\n";
            f << std::fixed << std::setprecision(2);
            auto writeOrder = [&](const PurchaseOrder& po) {
                f << escapeCsv(po.orderId) << "," << escapeCsv(po.supplierId) << ","
                  << escapeCsv(po.supplierName) << "," << escapeCsv(po.productId) << ","
                  << escapeCsv(po.productName) << "," << escapeCsv(po.warehouseId) << ","
                  << po.quantity << "," << po.unitCost << "," << po.totalCost << ","
                  << escapeCsv(po.orderDate) << "," << escapeCsv(po.status) << ","
                  << escapeCsv(po.notes) << "\n";
            };
            auto pending = system.pendingOrders();
            for (std::size_t i = 0; i < pending.size(); ++i) writeOrder(pending[i]);
            const auto& hist = system.orderHistory();
            for (std::size_t i = 0; i < hist.size(); ++i) writeOrder(hist[i]);
        }

        // 7. Sales Invoices & Line Items
        {
            std::ofstream fi(fs::path(m_dataDir) / "sales_invoices.csv", std::ios::trunc);
            std::ofstream fl(fs::path(m_dataDir) / "sales_items.csv", std::ios::trunc);
            if (!fi || !fl) { outError = "Failed to open sales CSV files for writing."; return false; }
            fi << "invoiceId,customerId,customerName,invoiceDate,subtotal,discountPercent,taxPercent,grandTotal,paymentMethod,notes\n";
            fl << "invoiceId,productId,productName,unit,quantity,unitPrice,lineTotal\n";
            fi << std::fixed << std::setprecision(2);
            fl << std::fixed << std::setprecision(2);
            const auto& sales = system.salesInvoices();
            for (std::size_t i = 0; i < sales.size(); ++i) {
                const auto& inv = sales[i];
                fi << escapeCsv(inv.invoiceId) << "," << escapeCsv(inv.customerId) << ","
                   << escapeCsv(inv.customerName) << "," << escapeCsv(inv.invoiceDate) << ","
                   << inv.subtotal << "," << inv.discountPercent << "," << inv.taxPercent << ","
                   << inv.grandTotal << "," << escapeCsv(inv.paymentMethod) << ","
                   << escapeCsv(inv.notes) << "\n";
                for (std::size_t j = 0; j < inv.items.size(); ++j) {
                    const auto& it = inv.items[j];
                    fl << escapeCsv(inv.invoiceId) << "," << escapeCsv(it.productId) << ","
                       << escapeCsv(it.productName) << "," << escapeCsv(it.unit) << ","
                       << it.quantity << "," << it.unitPrice << "," << it.lineTotal << "\n";
                }
            }
        }

        // 8. Stock Movements
        {
            std::ofstream f(fs::path(m_dataDir) / "stock_movements.csv", std::ios::trunc);
            if (!f) { outError = "Failed to open stock_movements.csv for writing."; return false; }
            f << "movementId,productId,productName,warehouseId,type,quantityChange,previousQty,newQty,timestamp,referenceId,reason\n";
            const auto& logs = system.stockMovements();
            for (std::size_t i = 0; i < logs.size(); ++i) {
                const auto& m = logs[i];
                f << escapeCsv(m.movementId) << "," << escapeCsv(m.productId) << ","
                  << escapeCsv(m.productName) << "," << escapeCsv(m.warehouseId) << ","
                  << escapeCsv(m.type) << "," << m.quantityChange << ","
                  << m.previousQty << "," << m.newQty << ","
                  << escapeCsv(m.timestamp) << "," << escapeCsv(m.referenceId) << ","
                  << escapeCsv(m.reason) << "\n";
            }
        }

        return true;
    } catch (const std::exception& ex) {
        outError = ex.what();
        return false;
    }
}

bool FileStorage::loadAll(InventorySystem& system, std::string& outError) const {
    try {
        system.clearAll();
        std::string line;

        // 1. Categories
        if (std::ifstream f(fs::path(m_dataDir) / "categories.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 1 && !cols[0].empty()) {
                    system.rawAddCategory(cols[0]);
                }
            }
        }

        // 2. Warehouses
        if (std::ifstream f(fs::path(m_dataDir) / "warehouses.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 6) {
                    Warehouse w;
                    w.id = cols[0];
                    w.name = cols[1];
                    w.location = cols[2];
                    w.manager = cols[3];
                    w.capacityUnits = safeToInt(cols[4], 5000);
                    w.notes = cols[5];
                    system.rawAddWarehouse(w);
                }
            }
        }

        // 3. Suppliers
        if (std::ifstream f(fs::path(m_dataDir) / "suppliers.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 7) {
                    Supplier s;
                    s.id = cols[0];
                    s.name = cols[1];
                    s.contactPerson = cols[2];
                    s.phone = cols[3];
                    s.email = cols[4];
                    s.city = cols[5];
                    s.categoriesSupplied = cols[6];
                    system.rawAddSupplier(s);
                }
            }
        }

        // 4. Customers
        if (std::ifstream f(fs::path(m_dataDir) / "customers.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 6) {
                    Customer c;
                    c.id = cols[0];
                    c.name = cols[1];
                    c.phone = cols[2];
                    c.email = cols[3];
                    c.address = cols[4];
                    c.customerType = cols[5];
                    system.rawAddCustomer(c);
                }
            }
        }

        // 5. Products
        if (std::ifstream f(fs::path(m_dataDir) / "products.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 13) {
                    Product p;
                    p.id = cols[0];
                    p.name = cols[1];
                    p.category = cols[2];
                    p.dimensions = cols[3];
                    p.thickness = cols[4];
                    p.unit = cols[5];
                    p.purchasePrice = safeToDouble(cols[6]);
                    p.sellingPrice = safeToDouble(cols[7]);
                    p.supplierId = cols[8];
                    p.supplierName = cols[9];
                    p.warehouseId = cols[10];
                    p.quantity = safeToInt(cols[11]);
                    p.minStockLevel = safeToInt(cols[12], 10);
                    system.rawAddProduct(p);
                }
            }
        }

        // 6. Purchases
        if (std::ifstream f(fs::path(m_dataDir) / "purchases.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 12) {
                    PurchaseOrder po;
                    po.orderId = cols[0];
                    po.supplierId = cols[1];
                    po.supplierName = cols[2];
                    po.productId = cols[3];
                    po.productName = cols[4];
                    po.warehouseId = cols[5];
                    po.quantity = safeToInt(cols[6]);
                    po.unitCost = safeToDouble(cols[7]);
                    po.totalCost = safeToDouble(cols[8]);
                    po.orderDate = cols[9];
                    po.status = cols[10];
                    po.notes = cols[11];
                    if (po.status == "Pending") {
                        system.rawAddPendingOrder(po);
                    } else {
                        system.rawAddOrderHistory(po);
                    }
                }
            }
        }

        // 7. Sales Invoices & Items
        DynamicArray<SaleInvoice> loadedInvoices;
        if (std::ifstream fi(fs::path(m_dataDir) / "sales_invoices.csv"); fi) {
            std::getline(fi, line);
            while (std::getline(fi, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 10) {
                    SaleInvoice inv;
                    inv.invoiceId = cols[0];
                    inv.customerId = cols[1];
                    inv.customerName = cols[2];
                    inv.invoiceDate = cols[3];
                    inv.subtotal = safeToDouble(cols[4]);
                    inv.discountPercent = safeToDouble(cols[5]);
                    inv.taxPercent = safeToDouble(cols[6]);
                    inv.grandTotal = safeToDouble(cols[7]);
                    inv.paymentMethod = cols[8];
                    inv.notes = cols[9];
                    loadedInvoices.pushBack(inv);
                }
            }
        }
        if (std::ifstream fl(fs::path(m_dataDir) / "sales_items.csv"); fl) {
            std::getline(fl, line);
            while (std::getline(fl, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 7) {
                    std::string invId = cols[0];
                    SaleItem item;
                    item.productId = cols[1];
                    item.productName = cols[2];
                    item.unit = cols[3];
                    item.quantity = safeToInt(cols[4]);
                    item.unitPrice = safeToDouble(cols[5]);
                    item.lineTotal = safeToDouble(cols[6]);
                    for (std::size_t i = 0; i < loadedInvoices.size(); ++i) {
                        if (loadedInvoices[i].invoiceId == invId) {
                            loadedInvoices[i].items.pushBack(item);
                            break;
                        }
                    }
                }
            }
        }
        for (std::size_t i = 0; i < loadedInvoices.size(); ++i) {
            system.rawAddSaleInvoice(loadedInvoices[i]);
        }

        // 8. Stock Movements
        if (std::ifstream f(fs::path(m_dataDir) / "stock_movements.csv"); f) {
            std::getline(f, line);
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                auto cols = parseCsvLine(line);
                if (cols.size() >= 11) {
                    StockMovement sm;
                    sm.movementId = cols[0];
                    sm.productId = cols[1];
                    sm.productName = cols[2];
                    sm.warehouseId = cols[3];
                    sm.type = cols[4];
                    sm.quantityChange = safeToInt(cols[5]);
                    sm.previousQty = safeToInt(cols[6]);
                    sm.newQty = safeToInt(cols[7]);
                    sm.timestamp = cols[8];
                    sm.referenceId = cols[9];
                    sm.reason = cols[10];
                    system.rawAddStockMovement(sm);
                }
            }
        }

        return true;
    } catch (const std::exception& ex) {
        outError = ex.what();
        return false;
    }
}

} // namespace i2
