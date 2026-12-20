#include "PurchasesPage.h"
#include "../Theme.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace i2 {

PurchasesPage::PurchasesPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* title = new QLabel("Purchase Management & Pending Orders Queue (FIFO)");
    title->setObjectName("pageTitle");
    root->addWidget(title);

    // Create PO Card
    auto* formCard = new QFrame();
    formCard->setObjectName("card");
    auto* grid = new QGridLayout(formCard);
    grid->setContentsMargins(14, 12, 14, 12);
    grid->setSpacing(10);

    m_supCombo = new QComboBox();
    m_prodCombo = new QComboBox();
    connect(m_prodCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PurchasesPage::onProductChanged);

    m_qtySpin = new QSpinBox();
    m_qtySpin->setRange(1, 100000);
    m_qtySpin->setValue(25);

    m_costSpin = new QDoubleSpinBox();
    m_costSpin->setRange(0, 10000000);
    m_costSpin->setPrefix("PKR ");

    m_notesEdit = new QLineEdit();
    m_notesEdit->setPlaceholderText("Delivery instructions or PO notes...");

    auto* btnEnqueue = new QPushButton("+ Enqueue Purchase Order");
    btnEnqueue->setObjectName("primaryBtn");
    connect(btnEnqueue, &QPushButton::clicked, this, &PurchasesPage::onCreateOrder);

    grid->addWidget(new QLabel("Supplier:"), 0, 0);
    grid->addWidget(m_supCombo, 0, 1);
    grid->addWidget(new QLabel("Product:"), 0, 2);
    grid->addWidget(m_prodCombo, 0, 3);
    grid->addWidget(new QLabel("Order Quantity:"), 1, 0);
    grid->addWidget(m_qtySpin, 1, 1);
    grid->addWidget(new QLabel("Unit Cost:"), 1, 2);
    grid->addWidget(m_costSpin, 1, 3);
    grid->addWidget(new QLabel("Notes:"), 2, 0);
    grid->addWidget(m_notesEdit, 2, 1, 1, 2);
    grid->addWidget(btnEnqueue, 2, 3);
    root->addWidget(formCard);

    // Pending Orders Queue Section
    auto* qHeader = new QHBoxLayout();
    auto* qTitle = new QLabel("Pending Purchase Orders (Stored in Custom FIFO OrderQueue)");
    qTitle->setObjectName("sectionTitle");
    qHeader->addWidget(qTitle);
    qHeader->addStretch();

    auto* btnFifo = new QPushButton("Confirm Next (FIFO Dequeue)");
    btnFifo->setObjectName("primaryBtn");
    connect(btnFifo, &QPushButton::clicked, this, &PurchasesPage::onConfirmNextFIFO);

    auto* btnConfSel = new QPushButton("Confirm Selected");
    btnConfSel->setObjectName("darkBtn");
    connect(btnConfSel, &QPushButton::clicked, this, &PurchasesPage::onConfirmSelected);

    auto* btnCancel = new QPushButton("Cancel Selected");
    btnCancel->setObjectName("dangerBtn");
    connect(btnCancel, &QPushButton::clicked, this, &PurchasesPage::onCancelSelected);

    qHeader->addWidget(btnFifo);
    qHeader->addWidget(btnConfSel);
    qHeader->addWidget(btnCancel);
    root->addLayout(qHeader);

    m_pendingTable = new QTableWidget(0, 8);
    m_pendingTable->setHorizontalHeaderLabels({"Queue Pos", "Order ID", "Date", "Supplier", "Product", "Qty", "Total Cost", "Notes"});
    Theme::styleTable(m_pendingTable);
    root->addWidget(m_pendingTable, 1);

    auto* hTitle = new QLabel("Completed & Cancelled Purchase History");
    hTitle->setObjectName("sectionTitle");
    root->addWidget(hTitle);

    m_historyTable = new QTableWidget(0, 7);
    m_historyTable->setHorizontalHeaderLabels({"Order ID", "Date", "Supplier", "Product", "Qty", "Total Cost", "Status"});
    Theme::styleTable(m_historyTable);
    root->addWidget(m_historyTable, 1);

    refresh();
}

void PurchasesPage::refresh() {
    m_supCombo->clear();
    const auto& sups = m_system->suppliers();
    for (std::size_t i = 0; i < sups.size(); ++i) {
        m_supCombo->addItem(QString("%1 - %2").arg(QString::fromStdString(sups[i].id), QString::fromStdString(sups[i].name)),
                            QString::fromStdString(sups[i].id));
    }

    m_prodCombo->blockSignals(true);
    m_prodCombo->clear();
    auto prods = m_system->allProducts();
    for (std::size_t i = 0; i < prods.size(); ++i) {
        m_prodCombo->addItem(QString("%1 — %2").arg(QString::fromStdString(prods[i].id), QString::fromStdString(prods[i].name)),
                             QString::fromStdString(prods[i].id));
    }
    m_prodCombo->blockSignals(false);
    onProductChanged();

    auto pending = m_system->pendingOrders();
    m_pendingTable->setRowCount(static_cast<int>(pending.size()));
    for (std::size_t i = 0; i < pending.size(); ++i) {
        const auto& po = pending[i];
        int r = static_cast<int>(i);
        m_pendingTable->setItem(r, 0, new QTableWidgetItem(i == 0 ? "#1 (FRONT)" : QString("#%1").arg(i + 1)));
        m_pendingTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(po.orderId)));
        m_pendingTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(po.orderDate)));
        m_pendingTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(po.supplierName)));
        m_pendingTable->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(po.productName)));
        m_pendingTable->setItem(r, 5, new QTableWidgetItem(QString::number(po.quantity)));
        m_pendingTable->setItem(r, 6, new QTableWidgetItem(Theme::formatPKR(po.totalCost)));
        m_pendingTable->setItem(r, 7, new QTableWidgetItem(QString::fromStdString(po.notes)));
    }
    m_pendingTable->resizeColumnsToContents();

    const auto& hist = m_system->orderHistory();
    m_historyTable->setRowCount(static_cast<int>(hist.size()));
    for (std::size_t i = 0; i < hist.size(); ++i) {
        const auto& po = hist[hist.size() - 1 - i];
        int r = static_cast<int>(i);
        m_historyTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(po.orderId)));
        m_historyTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(po.orderDate)));
        m_historyTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(po.supplierName)));
        m_historyTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(po.productName)));
        m_historyTable->setItem(r, 4, new QTableWidgetItem(QString::number(po.quantity)));
        m_historyTable->setItem(r, 5, new QTableWidgetItem(Theme::formatPKR(po.totalCost)));
        auto* stItem = new QTableWidgetItem(QString::fromStdString(po.status));
        stItem->setForeground(po.status == "Confirmed" ? QColor("#059669") : QColor("#DC2626"));
        m_historyTable->setItem(r, 6, stItem);
    }
    m_historyTable->resizeColumnsToContents();
}

void PurchasesPage::onProductChanged() {
    if (m_prodCombo->count() == 0) return;
    Product p;
    if (m_system->findProductById(m_prodCombo->currentData().toString().toStdString(), p)) {
        m_costSpin->setValue(p.purchasePrice);
    }
}

void PurchasesPage::onCreateOrder() {
    if (m_prodCombo->count() == 0) return;
    PurchaseOrder po;
    po.orderId = m_system->generateNextOrderId();
    po.supplierId = m_supCombo->currentData().toString().toStdString();
    int sIdx = m_supCombo->currentIndex();
    po.supplierName = (sIdx >= 0 && static_cast<std::size_t>(sIdx) < m_system->suppliers().size())
                          ? m_system->suppliers()[sIdx].name : "Supplier";
    po.productId = m_prodCombo->currentData().toString().toStdString();
    po.quantity = m_qtySpin->value();
    po.unitCost = m_costSpin->value();
    po.notes = m_notesEdit->text().trimmed().toStdString();

    std::string err;
    if (!m_system->createPurchaseOrder(po, err)) {
        QMessageBox::warning(this, "Order Error", QString::fromStdString(err));
        return;
    }
    m_notesEdit->clear();
    emit dataChanged();
}

void PurchasesPage::onConfirmNextFIFO() {
    PurchaseOrder confirmed;
    std::string err;
    if (!m_system->confirmNextPendingOrder(confirmed, err)) {
        QMessageBox::information(this, "Queue Empty", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(this, "Order Received (FIFO)",
                             QString("Dequeued & Confirmed %1!\nAdded +%2 units of %3 to inventory.")
                                 .arg(QString::fromStdString(confirmed.orderId))
                                 .arg(confirmed.quantity)
                                 .arg(QString::fromStdString(confirmed.productName)));
    emit dataChanged();
}

void PurchasesPage::onConfirmSelected() {
    int r = m_pendingTable->currentRow();
    if (r < 0) {
        QMessageBox::information(this, "Select Order", "Select a pending order row first.");
        return;
    }
    std::string orderId = m_pendingTable->item(r, 1)->text().toStdString();
    std::string err;
    if (!m_system->confirmPurchaseOrderById(orderId, err)) {
        QMessageBox::warning(this, "Confirm Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void PurchasesPage::onCancelSelected() {
    int r = m_pendingTable->currentRow();
    if (r < 0) return;
    std::string orderId = m_pendingTable->item(r, 1)->text().toStdString();
    std::string err;
    if (!m_system->cancelPurchaseOrderById(orderId, err)) {
        QMessageBox::warning(this, "Cancel Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

} // namespace i2
