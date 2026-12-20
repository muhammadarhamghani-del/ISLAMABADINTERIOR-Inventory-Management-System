#include "MainWindow.h"
#include "Theme.h"
#include "pages/AlertsReportsPage.h"
#include "pages/DashboardPage.h"
#include "pages/DataStructuresPage.h"
#include "pages/InventoryPage.h"
#include "pages/ProductsPage.h"
#include "pages/PurchasesPage.h"
#include "pages/SalesPage.h"
#include "pages/SuppliersCustomersPage.h"
#include "pages/WarehousesPage.h"

#include <QApplication>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QStyle>
#include <QVBoxLayout>

namespace i2 {

MainWindow::MainWindow(InventorySystem* system, QWidget* parent)
    : QMainWindow(parent), m_system(system) {
    setWindowTitle("ISLAMABADINTERIOR (I²) — Inventory & Warehouse Management System");
    resize(1380, 860);
    setMinimumSize(1120, 720);

    auto* central = new QWidget();
    setCentralWidget(central);
    auto* mainH = new QHBoxLayout(central);
    mainH->setContentsMargins(0, 0, 0, 0);
    mainH->setSpacing(0);

    // ==================== DARK CHARCOAL SIDEBAR ====================
    auto* sidebar = new QFrame();
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(242);
    auto* sideLay = new QVBoxLayout(sidebar);
    sideLay->setContentsMargins(0, 0, 0, 14);
    sideLay->setSpacing(2);

    // Brand Identity Block (I² Logo + ISLAMABADINTERIOR)
    auto* brandFrame = new QFrame();
    brandFrame->setStyleSheet("background-color: #111318; border-bottom: 1px solid #262B36; padding: 14px 14px;");
    auto* brandLay = new QHBoxLayout(brandFrame);
    brandLay->setContentsMargins(12, 12, 12, 12);
    brandLay->setSpacing(10);

    auto* logoBadge = new QLabel("I²");
    logoBadge->setFixedSize(44, 44);
    logoBadge->setAlignment(Qt::AlignCenter);
    logoBadge->setStyleSheet(
        "background-color: #F2B830; color: #161920; font-size: 20px; font-weight: 900;"
        "border-radius: 8px; border: 2px solid #FDE68A;");

    auto* brandTextLay = new QVBoxLayout();
    brandTextLay->setSpacing(1);
    auto* lblBrand = new QLabel("ISLAMABAD");
    lblBrand->setStyleSheet("color: #FFFFFF; font-size: 14px; font-weight: 900; letter-spacing: 1px;");
    auto* lblBrand2 = new QLabel("INTERIOR");
    lblBrand2->setStyleSheet("color: #F2B830; font-size: 13px; font-weight: 800; letter-spacing: 2px;");
    auto* lblTag = new QLabel("Inventory & Warehouse");
    lblTag->setStyleSheet("color: #94A3B8; font-size: 10px;");
    brandTextLay->addWidget(lblBrand);
    brandTextLay->addWidget(lblBrand2);
    brandTextLay->addWidget(lblTag);

    brandLay->addWidget(logoBadge);
    brandLay->addLayout(brandTextLay);
    sideLay->addWidget(brandFrame);
    sideLay->addSpacing(8);

    const QStringList navItems = {
        "  01  Dashboard",
        "  02  Products Catalog",
        "  03  Inventory Control",
        "  04  Warehouses",
        "  05  Suppliers",
        "  06  Purchases && Queue",
        "  07  Customers",
        "  08  Sales && Invoices",
        "  09  Low-Stock Alerts",
        "  10  Reports && Analytics",
        "  11  Data Structures Lab"
    };

    for (int i = 0; i < navItems.size(); ++i) {
        auto* btn = new QPushButton(navItems[i]);
        btn->setObjectName("navBtn");
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, i]() { navigateTo(i); });
        sideLay->addWidget(btn);
        m_navButtons.push_back(btn);
    }

    sideLay->addStretch();

    auto* footer = new QLabel("Air University Islamabad\nBSCS-III Data Structures Lab\nC++17 + Qt6 Widgets");
    footer->setStyleSheet("color: #64748B; font-size: 10px; padding: 10px 16px;");
    sideLay->addWidget(footer);

    mainH->addWidget(sidebar);

    // ==================== RIGHT CONTENT AREA ====================
    auto* rightCol = new QVBoxLayout();
    rightCol->setContentsMargins(0, 0, 0, 0);
    rightCol->setSpacing(0);

    // Top Bar
    auto* topbar = new QFrame();
    topbar->setObjectName("topbar");
    topbar->setFixedHeight(54);
    auto* topLay = new QHBoxLayout(topbar);
    topLay->setContentsMargins(20, 6, 20, 6);

    m_topStatusLabel = new QLabel();
    m_topStatusLabel->setStyleSheet("color: #334155; font-size: 12px; font-weight: 600;");
    topLay->addWidget(m_topStatusLabel);
    topLay->addStretch();

    auto* btnSave = new QPushButton("Save Data");
    btnSave->setObjectName("darkBtn");
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSaveAll);

    auto* btnSample = new QPushButton("Load Sample Data");
    btnSample->setObjectName("outlineBtn");
    connect(btnSample, &QPushButton::clicked, this, &MainWindow::onReloadSampleData);

    topLay->addWidget(btnSample);
    topLay->addWidget(btnSave);
    rightCol->addWidget(topbar);

    // Stacked Pages
    m_stack = new QStackedWidget();
    m_dashboardPage = new DashboardPage(m_system);
    m_productsPage = new ProductsPage(m_system);
    m_inventoryPage = new InventoryPage(m_system);
    m_warehousesPage = new WarehousesPage(m_system);
    m_suppliersPage = new SuppliersPage(m_system);
    m_purchasesPage = new PurchasesPage(m_system);
    m_customersPage = new CustomersPage(m_system);
    m_salesPage = new SalesPage(m_system);
    m_lowStockPage = new LowStockPage(m_system);
    m_reportsPage = new ReportsPage(m_system);
    m_dsPage = new DataStructuresPage(m_system);

    m_stack->addWidget(m_dashboardPage);   // 0
    m_stack->addWidget(m_productsPage);    // 1
    m_stack->addWidget(m_inventoryPage);   // 2
    m_stack->addWidget(m_warehousesPage);  // 3
    m_stack->addWidget(m_suppliersPage);   // 4
    m_stack->addWidget(m_purchasesPage);   // 5
    m_stack->addWidget(m_customersPage);   // 6
    m_stack->addWidget(m_salesPage);       // 7
    m_stack->addWidget(m_lowStockPage);    // 8
    m_stack->addWidget(m_reportsPage);     // 9
    m_stack->addWidget(m_dsPage);          // 10

    connect(m_dashboardPage, &DashboardPage::navigateRequested, this, &MainWindow::navigateTo);
    connect(m_productsPage, &ProductsPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_inventoryPage, &InventoryPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_warehousesPage, &WarehousesPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_suppliersPage, &SuppliersPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_purchasesPage, &PurchasesPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_customersPage, &CustomersPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_salesPage, &SalesPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_lowStockPage, &LowStockPage::dataChanged, this, &MainWindow::refreshAllPages);
    connect(m_dsPage, &DataStructuresPage::dataChanged, this, &MainWindow::refreshAllPages);

    rightCol->addWidget(m_stack, 1);
    mainH->addLayout(rightCol, 1);

    refreshAllPages();
    navigateTo(0);
}

void MainWindow::navigateTo(int index) {
    if (index < 0 || index >= m_stack->count()) return;
    m_stack->setCurrentIndex(index);
    for (int i = 0; i < static_cast<int>(m_navButtons.size()); ++i) {
        m_navButtons[i]->setProperty("active", i == index);
        m_navButtons[i]->style()->unpolish(m_navButtons[i]);
        m_navButtons[i]->style()->polish(m_navButtons[i]);
    }
}

void MainWindow::refreshAllPages() {
    m_dashboardPage->refresh();
    m_productsPage->refresh();
    m_inventoryPage->refresh();
    m_warehousesPage->refresh();
    m_suppliersPage->refresh();
    m_purchasesPage->refresh();
    m_customersPage->refresh();
    m_salesPage->refresh();
    m_lowStockPage->refresh();
    m_reportsPage->refresh();
    m_dsPage->refresh();

    DashboardStats st = m_system->computeDashboardStats();
    m_topStatusLabel->setText(
        QString("ISLAMABADINTERIOR (I²)  |  Products: %1  |  Stock Value: %2  |  Low Stock: %3  |  Pending POs: %4")
            .arg(st.totalProducts)
            .arg(Theme::formatPKR(st.totalInventoryCostValue))
            .arg(st.lowStockCount)
            .arg(st.pendingPurchaseOrders));
}

void MainWindow::onSaveAll() {
    std::string err;
    if (!m_system->saveData(err)) {
        QMessageBox::warning(this, "Save Error", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(this, "Saved", "All inventory, order, and invoice data saved to " +
                                                QString::fromStdString(m_system->dataDirectory()));
}

void MainWindow::onReloadSampleData() {
    if (QMessageBox::question(this, "Load Sample Dataset",
                              "Reload the default ISLAMABADINTERIOR sample dataset (21 products across 15 categories)?") != QMessageBox::Yes) {
        return;
    }
    m_system->loadSampleDataset();
    std::string err;
    m_system->saveData(err);
    refreshAllPages();
}

void MainWindow::captureAllScreenshots(const QString& outputDir) {
    QDir().mkpath(outputDir);
    resize(1400, 860);
    show();
    QApplication::processEvents();

    struct Shot { int page; int dsTab; QString file; };
    const Shot shots[] = {
        {0, -1, "01_Dashboard.png"},
        {1, -1, "02_Products_Catalog.png"},
        {2, -1, "03_Inventory_Control.png"},
        {3, -1, "04_Warehouses.png"},
        {4, -1, "05_Suppliers.png"},
        {5, -1, "06_Purchases_Queue.png"},
        {6, -1, "07_Customers.png"},
        {7, -1, "08_Sales_Invoices.png"},
        {8, -1, "09_Low_Stock_Alerts.png"},
        {9, -1, "10_Reports_Analytics.png"},
        {10, 0, "11_DS_LinkedList.png"},
        {10, 1, "12_DS_HashTable.png"},
        {10, 2, "13_DS_Queue_FIFO.png"},
        {10, 3, "14_DS_BinarySearchTree.png"},
        {10, 4, "15_DS_Sorting_BigO.png"}
    };

    for (const auto& s : shots) {
        navigateTo(s.page);
        if (s.dsTab >= 0) {
            m_dsPage->setActiveTab(s.dsTab);
        }
        QApplication::processEvents();
        QPixmap pix = grab();
        pix.save(outputDir + "/" + s.file, "PNG");
    }
}

} // namespace i2
