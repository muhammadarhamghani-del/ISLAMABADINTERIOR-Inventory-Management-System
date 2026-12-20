#pragma once

#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <vector>
#include "../Source_Code/core/InventorySystem.h"

namespace i2 {

class DashboardPage;
class ProductsPage;
class InventoryPage;
class WarehousesPage;
class SuppliersPage;
class CustomersPage;
class PurchasesPage;
class SalesPage;
class LowStockPage;
class ReportsPage;
class DataStructuresPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(InventorySystem* system, QWidget* parent = nullptr);

    void navigateTo(int index);
    void refreshAllPages();
    void captureAllScreenshots(const QString& outputDir);

private slots:
    void onSaveAll();
    void onReloadSampleData();

private:
    InventorySystem* m_system;
    QStackedWidget* m_stack = nullptr;
    std::vector<QPushButton*> m_navButtons;
    QLabel* m_topStatusLabel = nullptr;

    DashboardPage* m_dashboardPage = nullptr;
    ProductsPage* m_productsPage = nullptr;
    InventoryPage* m_inventoryPage = nullptr;
    WarehousesPage* m_warehousesPage = nullptr;
    SuppliersPage* m_suppliersPage = nullptr;
    CustomersPage* m_customersPage = nullptr;
    PurchasesPage* m_purchasesPage = nullptr;
    SalesPage* m_salesPage = nullptr;
    LowStockPage* m_lowStockPage = nullptr;
    ReportsPage* m_reportsPage = nullptr;
    DataStructuresPage* m_dsPage = nullptr;
};

} // namespace i2
