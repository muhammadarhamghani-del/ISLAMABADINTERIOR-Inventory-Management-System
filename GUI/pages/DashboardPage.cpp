#include "DashboardPage.h"
#include "../Theme.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <map>

namespace i2 {

DashboardPage::DashboardPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(16);

    // Header row
    auto* headerRow = new QHBoxLayout();
    auto* titleBox = new QVBoxLayout();
    auto* title = new QLabel("Executive Dashboard");
    title->setObjectName("pageTitle");
    auto* subtitle = new QLabel("ISLAMABADINTERIOR (I²) — Live Inventory, Warehouse & Business Overview");
    subtitle->setStyleSheet("color: #6B7280; font-size: 12px;");
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    headerRow->addLayout(titleBox);
    headerRow->addStretch();

    auto* btnAddProd = new QPushButton("+ Add Product");
    btnAddProd->setObjectName("primaryBtn");
    connect(btnAddProd, &QPushButton::clicked, this, [this]() { emit navigateRequested(1); });

    auto* btnNewSale = new QPushButton("New Sale Invoice");
    btnNewSale->setObjectName("darkBtn");
    connect(btnNewSale, &QPushButton::clicked, this, [this]() { emit navigateRequested(7); });

    auto* btnDsDemo = new QPushButton("DS Visualizer");
    btnDsDemo->setObjectName("outlineBtn");
    connect(btnDsDemo, &QPushButton::clicked, this, [this]() { emit navigateRequested(10); });

    headerRow->addWidget(btnAddProd);
    headerRow->addWidget(btnNewSale);
    headerRow->addWidget(btnDsDemo);
    root->addLayout(headerRow);

    // 6 KPI Cards (2 rows x 3 cols)
    auto* kpiGrid = new QGridLayout();
    kpiGrid->setSpacing(12);
    kpiGrid->addWidget(Theme::createKpiCard("Total Products", "0", "Across categories", "#F2B830", &m_valProducts, &m_subProducts), 0, 0);
    kpiGrid->addWidget(Theme::createKpiCard("Units In Stock", "0", "Total physical stock", "#1E222B", &m_valUnits), 0, 1);
    kpiGrid->addWidget(Theme::createKpiCard("Inventory Valuation", "PKR 0", "Purchase cost basis", "#0F766E", &m_valStockValue), 0, 2);
    kpiGrid->addWidget(Theme::createKpiCard("Total Sales Revenue", "PKR 0", "Confirmed invoices", "#2563EB", &m_valRevenue, &m_subRevenue), 1, 0);
    kpiGrid->addWidget(Theme::createKpiCard("Low / Out of Stock", "0", "Needs replenishment", "#DC2626", &m_valLowStock), 1, 1);
    kpiGrid->addWidget(Theme::createKpiCard("Pending Orders (FIFO)", "0", "Waiting in OrderQueue", "#D97706", &m_valPendingPO), 1, 2);
    root->addLayout(kpiGrid);

    // Middle + Bottom split
    auto* splitRow = new QHBoxLayout();
    splitRow->setSpacing(14);

    // Left: Category Stock Value Chart
    auto* chartCard = new QFrame();
    chartCard->setObjectName("card");
    auto* chartLay = new QVBoxLayout(chartCard);
    chartLay->setContentsMargins(14, 12, 14, 12);
    auto* chartTitle = new QLabel("Top Categories by Stock Valuation (PKR)");
    chartTitle->setObjectName("sectionTitle");
    chartLay->addWidget(chartTitle);
    m_chart = new CategoryBarChartWidget();
    chartLay->addWidget(m_chart, 1);
    splitRow->addWidget(chartCard, 3);

    // Right: Low Stock Watchlist
    auto* lowCard = new QFrame();
    lowCard->setObjectName("card");
    auto* lowLay = new QVBoxLayout(lowCard);
    lowLay->setContentsMargins(14, 12, 14, 12);
    auto* lowHeader = new QHBoxLayout();
    auto* lowTitle = new QLabel("Low-Stock Alerts Watchlist");
    lowTitle->setObjectName("sectionTitle");
    auto* btnAllAlerts = new QPushButton("View All ->");
    btnAllAlerts->setObjectName("outlineBtn");
    connect(btnAllAlerts, &QPushButton::clicked, this, [this]() { emit navigateRequested(8); });
    lowHeader->addWidget(lowTitle);
    lowHeader->addStretch();
    lowHeader->addWidget(btnAllAlerts);
    lowLay->addLayout(lowHeader);

    m_lowStockTable = new QTableWidget(0, 4);
    m_lowStockTable->setHorizontalHeaderLabels({"ID", "Product", "Qty", "Status"});
    Theme::styleTable(m_lowStockTable);
    lowLay->addWidget(m_lowStockTable, 1);
    splitRow->addWidget(lowCard, 2);

    root->addLayout(splitRow, 3);

    // Bottom: Recent Stock Movements
    auto* movCard = new QFrame();
    movCard->setObjectName("card");
    auto* movLay = new QVBoxLayout(movCard);
    movLay->setContentsMargins(14, 10, 14, 10);
    auto* movTitle = new QLabel("Recent Inventory Movements");
    movTitle->setObjectName("sectionTitle");
    movLay->addWidget(movTitle);

    m_recentMovTable = new QTableWidget(0, 6);
    m_recentMovTable->setHorizontalHeaderLabels({"ID", "Timestamp", "Product", "Type", "Change", "Reference"});
    Theme::styleTable(m_recentMovTable);
    m_recentMovTable->setMaximumHeight(165);
    movLay->addWidget(m_recentMovTable);
    root->addWidget(movCard, 2);

    refresh();
}

void DashboardPage::refresh() {
    DashboardStats st = m_system->computeDashboardStats();
    m_valProducts->setText(Theme::formatNumber(st.totalProducts));
    m_subProducts->setText(QString("%1 categories | %2 warehouses").arg(st.totalCategories).arg(st.totalWarehouses));
    m_valUnits->setText(Theme::formatNumber(st.totalUnitsInStock));
    m_valStockValue->setText(Theme::formatPKR(st.totalInventoryCostValue));
    m_valRevenue->setText(Theme::formatPKR(st.totalSalesRevenue));
    m_subRevenue->setText(QString("%1 invoices | %2 customers").arg(st.totalSalesInvoices).arg(st.totalCustomers));
    m_valLowStock->setText(QString("%1 (%2 out)").arg(st.lowStockCount).arg(st.outOfStockCount));
    m_valPendingPO->setText(QString::number(st.pendingPurchaseOrders));

    // Aggregate category valuation for chart
    std::map<std::string, std::pair<double, int>> catTotals;
    auto all = m_system->allProducts();
    for (std::size_t i = 0; i < all.size(); ++i) {
        catTotals[all[i].category].first += all[i].stockValue();
        catTotals[all[i].category].second += all[i].quantity;
    }
    std::vector<CategoryBarChartWidget::BarItem> bars;
    for (const auto& kv : catTotals) {
        bars.push_back({QString::fromStdString(kv.first), kv.second.first, kv.second.second});
    }
    std::sort(bars.begin(), bars.end(), [](const auto& a, const auto& b) { return a.value > b.value; });
    m_chart->setItems(bars);

    // Populate Low Stock Watchlist
    auto low = m_system->lowStockProducts();
    m_lowStockTable->setRowCount(static_cast<int>(low.size()));
    for (std::size_t i = 0; i < low.size(); ++i) {
        const auto& p = low[i];
        int r = static_cast<int>(i);
        m_lowStockTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(p.id)));
        m_lowStockTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(p.name)));
        m_lowStockTable->setItem(r, 2, new QTableWidgetItem(QString("%1 / %2").arg(p.quantity).arg(p.minStockLevel)));
        auto* statusItem = new QTableWidgetItem(p.isOutOfStock() ? "OUT OF STOCK" : "LOW STOCK");
        statusItem->setForeground(p.isOutOfStock() ? QColor("#DC2626") : QColor("#D97706"));
        QFont f = statusItem->font();
        f.setBold(true);
        statusItem->setFont(f);
        m_lowStockTable->setItem(r, 3, statusItem);
    }
    m_lowStockTable->resizeColumnsToContents();

    // Recent Stock Movements (latest 5)
    const auto& logs = m_system->stockMovements();
    int showCount = std::min<int>(5, static_cast<int>(logs.size()));
    m_recentMovTable->setRowCount(showCount);
    for (int i = 0; i < showCount; ++i) {
        const auto& m = logs[logs.size() - 1 - i];
        m_recentMovTable->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(m.movementId)));
        m_recentMovTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(m.timestamp)));
        m_recentMovTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(m.productName)));
        m_recentMovTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(m.type)));
        QString chg = (m.quantityChange >= 0 ? "+" : "") + QString::number(m.quantityChange);
        auto* chgItem = new QTableWidgetItem(chg);
        chgItem->setForeground(m.quantityChange >= 0 ? QColor("#059669") : QColor("#DC2626"));
        m_recentMovTable->setItem(i, 4, chgItem);
        m_recentMovTable->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(m.referenceId)));
    }
    m_recentMovTable->resizeColumnsToContents();
}

} // namespace i2
