#pragma once

#include <string>
#include "../datastructures/DynamicArray.h"

namespace i2 {

struct Product {
    std::string id;
    std::string name;
    std::string category;
    std::string dimensions;
    std::string thickness;
    std::string unit;
    double purchasePrice = 0.0;
    double sellingPrice = 0.0;
    std::string supplierId;
    std::string supplierName;
    std::string warehouseId;
    int quantity = 0;
    int minStockLevel = 10;

    double stockValue() const {
        return purchasePrice * static_cast<double>(quantity);
    }

    double retailValue() const {
        return sellingPrice * static_cast<double>(quantity);
    }

    double profitPerUnit() const {
        return sellingPrice - purchasePrice;
    }

    bool isLowStock() const {
        return quantity <= minStockLevel;
    }

    bool isOutOfStock() const {
        return quantity <= 0;
    }
};

struct Warehouse {
    std::string id;
    std::string name;
    std::string location;
    std::string manager;
    int capacityUnits = 5000;
    std::string notes;
};

struct Supplier {
    std::string id;
    std::string name;
    std::string contactPerson;
    std::string phone;
    std::string email;
    std::string city;
    std::string categoriesSupplied;
};

struct Customer {
    std::string id;
    std::string name;
    std::string phone;
    std::string email;
    std::string address;
    std::string customerType; // Retail, Contractor, Interior Designer, Wholesale
};

struct PurchaseOrder {
    std::string orderId;
    std::string supplierId;
    std::string supplierName;
    std::string productId;
    std::string productName;
    std::string warehouseId;
    int quantity = 0;
    double unitCost = 0.0;
    double totalCost = 0.0;
    std::string orderDate;
    std::string status; // Pending, Confirmed, Cancelled
    std::string notes;
};

struct SaleItem {
    std::string productId;
    std::string productName;
    std::string unit;
    int quantity = 0;
    double unitPrice = 0.0;
    double lineTotal = 0.0;
};

struct SaleInvoice {
    std::string invoiceId;
    std::string customerId;
    std::string customerName;
    std::string invoiceDate;
    DynamicArray<SaleItem> items;
    double subtotal = 0.0;
    double discountPercent = 0.0;
    double taxPercent = 0.0;
    double grandTotal = 0.0;
    std::string paymentMethod; // Cash, Bank Transfer, JazzCash/EasyPaisa, Cheque
    std::string notes;
};

struct StockMovement {
    std::string movementId;
    std::string productId;
    std::string productName;
    std::string warehouseId;
    std::string type; // Stock In, Stock Out, Adjustment, Purchase, Sale, Transfer
    int quantityChange = 0;
    int previousQty = 0;
    int newQty = 0;
    std::string timestamp;
    std::string referenceId;
    std::string reason;
};

} // namespace i2
