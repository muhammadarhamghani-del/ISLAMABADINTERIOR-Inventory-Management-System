#include "InventoryPage.h"
#include "../Theme.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace i2 {

InventoryPage::InventoryPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(14);

    auto* title = new QLabel("Inventory Control — Stock In / Stock Out & Adjustments");
    title->setObjectName("pageTitle");
    root->addWidget(title);

    // Adjustment Form Card
    auto* formCard = new QFrame();
    formCard->setObjectName("card");
    auto* formLay = new QGridLayout(formCard);
    formLay->setContentsMargins(16, 14, 16, 14);
    formLay->setSpacing(10);

    m_prodCombo = new QComboBox();
    m_typeCombo = new QComboBox();
    m_typeCombo->addItems({"Stock In (+)", "Stock Out (-)", "Adjustment (+)", "Adjustment (-)"});
    m_qtySpin = new QSpinBox();
    m_qtySpin->setRange(1, 100000);
    m_qtySpin->setValue(10);
    m_refEdit = new QLineEdit();
    m_refEdit->setPlaceholderText("e.g., GRN-104 / AUDIT-2026");
    m_reasonEdit = new QLineEdit();
    m_reasonEdit->setPlaceholderText("e.g., Showroom restock, damaged sheets write-off...");

    auto* btnApply = new QPushButton("Apply Stock Movement");
    btnApply->setObjectName("primaryBtn");
    connect(btnApply, &QPushButton::clicked, this, &InventoryPage::onApplyStockAdjustment);

    formLay->addWidget(new QLabel("Product:"), 0, 0);
    formLay->addWidget(m_prodCombo, 0, 1, 1, 3);
    formLay->addWidget(new QLabel("Movement Type:"), 1, 0);
    formLay->addWidget(m_typeCombo, 1, 1);
    formLay->addWidget(new QLabel("Quantity:"), 1, 2);
    formLay->addWidget(m_qtySpin, 1, 3);
    formLay->addWidget(new QLabel("Reference ID:"), 2, 0);
    formLay->addWidget(m_refEdit, 2, 1);
    formLay->addWidget(new QLabel("Reason / Notes:"), 2, 2);
    formLay->addWidget(m_reasonEdit, 2, 3);
    formLay->addWidget(btnApply, 3, 3);

    root->addWidget(formCard);

    auto* logTitle = new QLabel("Complete Stock Movement Audit Log");
    logTitle->setObjectName("sectionTitle");
    root->addWidget(logTitle);

    m_logTable = new QTableWidget(0, 9);
    m_logTable->setHorizontalHeaderLabels({
        "Movement ID", "Timestamp", "Product ID", "Product Name", "Warehouse",
        "Type", "Delta", "Before -> After", "Reason"
    });
    Theme::styleTable(m_logTable);
    root->addWidget(m_logTable, 1);

    refresh();
}

void InventoryPage::refresh() {
    QString currentId = m_prodCombo->currentData().toString();
    m_prodCombo->clear();
    auto prods = m_system->allProducts();
    for (std::size_t i = 0; i < prods.size(); ++i) {
        const auto& p = prods[i];
        m_prodCombo->addItem(
            QString("%1 — %2 (Avail: %3 %4)").arg(QString::fromStdString(p.id), QString::fromStdString(p.name))
                .arg(p.quantity).arg(QString::fromStdString(p.unit)),
            QString::fromStdString(p.id));
    }
    int idx = m_prodCombo->findData(currentId);
    if (idx >= 0) m_prodCombo->setCurrentIndex(idx);

    const auto& logs = m_system->stockMovements();
    m_logTable->setRowCount(static_cast<int>(logs.size()));
    for (std::size_t i = 0; i < logs.size(); ++i) {
        const auto& m = logs[logs.size() - 1 - i]; // newest first
        int r = static_cast<int>(i);
        m_logTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(m.movementId)));
        m_logTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(m.timestamp)));
        m_logTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(m.productId)));
        m_logTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(m.productName)));
        m_logTable->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(m.warehouseId)));
        m_logTable->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(m.type)));

        QString deltaStr = (m.quantityChange >= 0 ? "+" : "") + QString::number(m.quantityChange);
        auto* deltaItem = new QTableWidgetItem(deltaStr);
        deltaItem->setForeground(m.quantityChange >= 0 ? QColor("#059669") : QColor("#DC2626"));
        QFont f = deltaItem->font();
        f.setBold(true);
        deltaItem->setFont(f);
        m_logTable->setItem(r, 6, deltaItem);

        m_logTable->setItem(r, 7, new QTableWidgetItem(QString("%1 -> %2").arg(m.previousQty).arg(m.newQty)));
        m_logTable->setItem(r, 8, new QTableWidgetItem(QString::fromStdString(m.reason)));
    }
    m_logTable->resizeColumnsToContents();
}

void InventoryPage::onApplyStockAdjustment() {
    if (m_prodCombo->count() == 0) return;
    std::string prodId = m_prodCombo->currentData().toString().toStdString();
    int qty = m_qtySpin->value();
    int typeIdx = m_typeCombo->currentIndex();
    int delta = (typeIdx == 0 || typeIdx == 2) ? qty : -qty;
    std::string typeName = (typeIdx == 0) ? "Stock In" : (typeIdx == 1 ? "Stock Out" : "Adjustment");
    std::string ref = m_refEdit->text().trimmed().toStdString();
    if (ref.empty()) ref = "MANUAL";
    std::string reason = m_reasonEdit->text().trimmed().toStdString();
    if (reason.empty()) reason = typeName + " via Inventory Control";

    std::string err;
    if (!m_system->adjustStock(prodId, delta, typeName, ref, reason, err)) {
        QMessageBox::warning(this, "Stock Adjustment Failed", QString::fromStdString(err));
        return;
    }
    m_refEdit->clear();
    m_reasonEdit->clear();
    emit dataChanged();
}

} // namespace i2
