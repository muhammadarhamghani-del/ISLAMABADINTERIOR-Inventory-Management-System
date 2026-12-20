#include "AlertsReportsPage.h"
#include "../Theme.h"

#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTextStream>
#include <QVBoxLayout>

namespace i2 {

// ================= LOW STOCK PAGE =================

LowStockPage::LowStockPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* top = new QHBoxLayout();
    auto* title = new QLabel("Low-Stock & Out-of-Stock Notifications");
    title->setObjectName("pageTitle");
    top->addWidget(title);
    top->addStretch();

    auto* btnReorder = new QPushButton("Quick Reorder Selected (Enqueue PO)");
    btnReorder->setObjectName("primaryBtn");
    connect(btnReorder, &QPushButton::clicked, this, &LowStockPage::onQuickReorder);
    top->addWidget(btnReorder);
    root->addLayout(top);

    m_summaryLabel = new QLabel();
    m_summaryLabel->setStyleSheet("background-color: #FEF3C7; color: #92400E; padding: 10px 14px; border-radius: 8px; font-weight: 700;");
    root->addWidget(m_summaryLabel);

    m_table = new QTableWidget(0, 8);
    m_table->setHorizontalHeaderLabels({
        "Product ID", "Product Name", "Category", "Supplier", "Warehouse",
        "Available Qty", "Min Threshold", "Severity"
    });
    Theme::styleTable(m_table);
    root->addWidget(m_table, 1);

    refresh();
}

void LowStockPage::refresh() {
    auto low = m_system->lowStockProducts();
    int outCount = 0;
    m_table->setRowCount(static_cast<int>(low.size()));
    for (std::size_t i = 0; i < low.size(); ++i) {
        const auto& p = low[i];
        if (p.isOutOfStock()) ++outCount;
        int r = static_cast<int>(i);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(p.id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(p.name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(p.category)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(p.supplierName)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(p.warehouseId)));
        m_table->setItem(r, 5, new QTableWidgetItem(QString::number(p.quantity)));
        m_table->setItem(r, 6, new QTableWidgetItem(QString::number(p.minStockLevel)));

        QString sev = p.isOutOfStock() ? "CRITICAL - OUT OF STOCK" : "WARNING - LOW STOCK";
        auto* sevItem = new QTableWidgetItem(sev);
        sevItem->setForeground(p.isOutOfStock() ? QColor("#DC2626") : QColor("#D97706"));
        QFont f = sevItem->font();
        f.setBold(true);
        sevItem->setFont(f);
        m_table->setItem(r, 7, sevItem);
    }
    m_table->resizeColumnsToContents();
    m_summaryLabel->setText(
        QString("Alert Summary: %1 product(s) below minimum threshold (%2 completely out of stock). Select a row and click 'Quick Reorder' to push a Purchase Order into the FIFO Queue.")
            .arg(low.size()).arg(outCount));
}

void LowStockPage::onQuickReorder() {
    int r = m_table->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Select Product", "Select a low-stock product row first.");
        return;
    }
    std::string pid = m_table->item(r, 0)->text().toStdString();
    Product p;
    if (!m_system->findProductById(pid, p)) return;

    bool ok = false;
    int qty = QInputDialog::getInt(this, "Quick Reorder",
                                   QString("Order quantity for %1 (current: %2, min: %3):")
                                       .arg(QString::fromStdString(p.name)).arg(p.quantity).arg(p.minStockLevel),
                                   std::max(20, p.minStockLevel * 2), 1, 100000, 1, &ok);
    if (!ok) return;

    PurchaseOrder po;
    po.orderId = m_system->generateNextOrderId();
    po.supplierId = p.supplierId;
    po.supplierName = p.supplierName;
    po.productId = p.id;
    po.warehouseId = p.warehouseId;
    po.quantity = qty;
    po.unitCost = p.purchasePrice;
    po.notes = "Auto-generated from Low-Stock Alert";

    std::string err;
    if (!m_system->createPurchaseOrder(po, err)) {
        QMessageBox::warning(this, "Reorder Failed", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(this, "PO Enqueued",
                             QString("Purchase Order %1 enqueued into Pending Orders FIFO Queue!").arg(QString::fromStdString(po.orderId)));
    emit dataChanged();
}

// ================= REPORTS PAGE =================

ReportsPage::ReportsPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* top = new QHBoxLayout();
    auto* title = new QLabel("Business Intelligence — Inventory & Sales Reports");
    title->setObjectName("pageTitle");
    top->addWidget(title);
    top->addStretch();

    m_reportCombo = new QComboBox();
    m_reportCombo->addItems({
        "Inventory Valuation Report",
        "Sales Revenue & Invoice Report",
        "Warehouse Stock Distribution Report",
        "Supplier Portfolio Report"
    });
    m_reportCombo->setMinimumWidth(260);
    connect(m_reportCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ReportsPage::onReportTypeChanged);

    auto* btnCsv = new QPushButton("Export CSV");
    btnCsv->setObjectName("primaryBtn");
    connect(btnCsv, &QPushButton::clicked, this, &ReportsPage::onExportCsv);

    auto* btnHtml = new QPushButton("Export Printable HTML");
    btnHtml->setObjectName("darkBtn");
    connect(btnHtml, &QPushButton::clicked, this, &ReportsPage::onExportHtml);

    top->addWidget(m_reportCombo);
    top->addWidget(btnCsv);
    top->addWidget(btnHtml);
    root->addLayout(top);

    m_kpiSummary = new QLabel();
    m_kpiSummary->setStyleSheet("background-color: #1E222B; color: #F2B830; padding: 12px 16px; border-radius: 8px; font-weight: 700; font-size: 13px;");
    root->addWidget(m_kpiSummary);

    m_table = new QTableWidget();
    Theme::styleTable(m_table);
    root->addWidget(m_table, 1);

    refresh();
}

void ReportsPage::refresh() {
    onReportTypeChanged();
}

void ReportsPage::onReportTypeChanged() {
    int idx = m_reportCombo->currentIndex();
    DashboardStats st = m_system->computeDashboardStats();

    if (idx == 0) {
        m_kpiSummary->setText(QString("Inventory Valuation — Cost Basis: %1  |  Retail Value: %2  |  Est. Gross Margin: %3")
                                  .arg(Theme::formatPKR(st.totalInventoryCostValue),
                                       Theme::formatPKR(st.totalInventoryRetailValue),
                                       Theme::formatPKR(st.totalInventoryRetailValue - st.totalInventoryCostValue)));
        auto prods = m_system->allProducts();
        m_table->setColumnCount(8);
        m_table->setHorizontalHeaderLabels({"ID", "Product", "Category", "Qty", "Cost Price", "Sell Price", "Cost Value", "Retail Value"});
        m_table->setRowCount(static_cast<int>(prods.size()));
        for (std::size_t i = 0; i < prods.size(); ++i) {
            const auto& p = prods[i];
            int r = static_cast<int>(i);
            m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(p.id)));
            m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(p.name)));
            m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(p.category)));
            m_table->setItem(r, 3, new QTableWidgetItem(QString::number(p.quantity)));
            m_table->setItem(r, 4, new QTableWidgetItem(Theme::formatPKR(p.purchasePrice)));
            m_table->setItem(r, 5, new QTableWidgetItem(Theme::formatPKR(p.sellingPrice)));
            m_table->setItem(r, 6, new QTableWidgetItem(Theme::formatPKR(p.stockValue())));
            m_table->setItem(r, 7, new QTableWidgetItem(Theme::formatPKR(p.retailValue())));
        }
    } else if (idx == 1) {
        m_kpiSummary->setText(QString("Sales Report — Total Invoices: %1  |  Total Revenue: %2  |  Confirmed Purchases Spend: %3")
                                  .arg(st.totalSalesInvoices)
                                  .arg(Theme::formatPKR(st.totalSalesRevenue),
                                       Theme::formatPKR(st.totalPurchaseSpend)));
        const auto& sales = m_system->salesInvoices();
        m_table->setColumnCount(7);
        m_table->setHorizontalHeaderLabels({"Invoice ID", "Date", "Customer", "Items", "Subtotal", "Discount %", "Grand Total"});
        m_table->setRowCount(static_cast<int>(sales.size()));
        for (std::size_t i = 0; i < sales.size(); ++i) {
            const auto& inv = sales[i];
            int r = static_cast<int>(i);
            m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(inv.invoiceId)));
            m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(inv.invoiceDate)));
            m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(inv.customerName)));
            m_table->setItem(r, 3, new QTableWidgetItem(QString::number(inv.items.size())));
            m_table->setItem(r, 4, new QTableWidgetItem(Theme::formatPKR(inv.subtotal)));
            m_table->setItem(r, 5, new QTableWidgetItem(QString("%1%").arg(inv.discountPercent, 0, 'f', 1)));
            m_table->setItem(r, 6, new QTableWidgetItem(Theme::formatPKR(inv.grandTotal)));
        }
    } else if (idx == 2) {
        m_kpiSummary->setText(QString("Warehouse Distribution — Active Warehouses: %1  |  Total Units Stored: %2")
                                  .arg(st.totalWarehouses).arg(Theme::formatNumber(st.totalUnitsInStock)));
        const auto& whs = m_system->warehouses();
        m_table->setColumnCount(6);
        m_table->setHorizontalHeaderLabels({"Warehouse ID", "Name", "Location", "Capacity", "Used Units", "Stock Value"});
        m_table->setRowCount(static_cast<int>(whs.size()));
        for (std::size_t i = 0; i < whs.size(); ++i) {
            const auto& w = whs[i];
            int r = static_cast<int>(i);
            m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(w.id)));
            m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(w.name)));
            m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(w.location)));
            m_table->setItem(r, 3, new QTableWidgetItem(Theme::formatNumber(w.capacityUnits)));
            m_table->setItem(r, 4, new QTableWidgetItem(Theme::formatNumber(m_system->warehouseUsedUnits(w.id))));
            m_table->setItem(r, 5, new QTableWidgetItem(Theme::formatPKR(m_system->warehouseStockValue(w.id))));
        }
    } else {
        m_kpiSummary->setText(QString("Supplier Portfolio — Registered Suppliers: %1  |  Total Products: %2")
                                  .arg(st.totalSuppliers).arg(st.totalProducts));
        const auto& sups = m_system->suppliers();
        auto prods = m_system->allProducts();
        m_table->setColumnCount(6);
        m_table->setHorizontalHeaderLabels({"Supplier ID", "Company Name", "City", "Contact", "Products Supplied", "Stock Value"});
        m_table->setRowCount(static_cast<int>(sups.size()));
        for (std::size_t i = 0; i < sups.size(); ++i) {
            const auto& s = sups[i];
            int pCount = 0;
            double val = 0.0;
            for (std::size_t j = 0; j < prods.size(); ++j) {
                if (prods[j].supplierId == s.id) { ++pCount; val += prods[j].stockValue(); }
            }
            int r = static_cast<int>(i);
            m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(s.id)));
            m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(s.name)));
            m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(s.city)));
            m_table->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(s.phone)));
            m_table->setItem(r, 4, new QTableWidgetItem(QString::number(pCount)));
            m_table->setItem(r, 5, new QTableWidgetItem(Theme::formatPKR(val)));
        }
    }
    m_table->resizeColumnsToContents();
}

void ReportsPage::onExportCsv() {
    QString path = QFileDialog::getSaveFileName(this, "Export Report CSV", "ISLAMABADINTERIOR_Report.csv", "CSV Files (*.csv)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&f);
    for (int c = 0; c < m_table->columnCount(); ++c) {
        if (c > 0) out << ",";
        out << "\"" << m_table->horizontalHeaderItem(c)->text() << "\"";
    }
    out << "\n";
    for (int r = 0; r < m_table->rowCount(); ++r) {
        for (int c = 0; c < m_table->columnCount(); ++c) {
            if (c > 0) out << ",";
            auto* item = m_table->item(r, c);
            out << "\"" << (item ? item->text() : "") << "\"";
        }
        out << "\n";
    }
    QMessageBox::information(this, "Exported", "Report exported to " + path);
}

void ReportsPage::onExportHtml() {
    QString path = QFileDialog::getSaveFileName(this, "Export Printable HTML Report", "ISLAMABADINTERIOR_Report.html", "HTML Files (*.html)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&f);
    out << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>ISLAMABADINTERIOR Report</title>"
        << "<style>body{font-family:Segoe UI,Arial;margin:30px;color:#1E222B;}h1{color:#161920;border-bottom:3px solid #F2B830;padding-bottom:8px;}"
        << ".summary{background:#1E222B;color:#F2B830;padding:12px;border-radius:6px;margin:16px 0;font-weight:bold;}"
        << "table{width:100%;border-collapse:collapse;}th{background:#1E222B;color:#fff;padding:10px;text-align:left;}"
        << "td{padding:8px 10px;border-bottom:1px solid #ddd;}tr:nth-child(even){background:#f8fafc;}</style></head><body>";
    out << "<h1>ISLAMABADINTERIOR (I&sup2;) — " << m_reportCombo->currentText() << "</h1>";
    out << "<div class='summary'>" << m_kpiSummary->text() << "</div><table><thead><tr>";
    for (int c = 0; c < m_table->columnCount(); ++c)
        out << "<th>" << m_table->horizontalHeaderItem(c)->text() << "</th>";
    out << "</tr></thead><tbody>";
    for (int r = 0; r < m_table->rowCount(); ++r) {
        out << "<tr>";
        for (int c = 0; c < m_table->columnCount(); ++c) {
            auto* item = m_table->item(r, c);
            out << "<td>" << (item ? item->text() : "") << "</td>";
        }
        out << "</tr>";
    }
    out << "</tbody></table></body></html>";
    QMessageBox::information(this, "Exported", "Printable HTML report saved to " + path);
}

} // namespace i2
