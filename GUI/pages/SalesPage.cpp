#include "SalesPage.h"
#include "../Theme.h"

#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QTextStream>
#include <QVBoxLayout>

namespace i2 {

SalesPage::SalesPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* title = new QLabel("Sales & Invoice Management");
    title->setObjectName("pageTitle");
    root->addWidget(title);

    auto* split = new QHBoxLayout();
    split->setSpacing(14);

    // LEFT: Invoice Builder
    auto* leftCard = new QFrame();
    leftCard->setObjectName("card");
    auto* leftLay = new QVBoxLayout(leftCard);
    leftLay->setContentsMargins(14, 12, 14, 12);
    leftLay->setSpacing(10);

    auto* bTitle = new QLabel("Create New Sales Invoice");
    bTitle->setObjectName("sectionTitle");
    leftLay->addWidget(bTitle);

    auto* formGrid = new QGridLayout();
    m_custCombo = new QComboBox();
    m_payCombo = new QComboBox();
    m_payCombo->addItems({"Cash", "Bank Transfer", "JazzCash / EasyPaisa", "Cheque"});
    m_prodCombo = new QComboBox();
    m_qtySpin = new QSpinBox();
    m_qtySpin->setRange(1, 10000);
    m_qtySpin->setValue(5);

    auto* btnAddCart = new QPushButton("+ Add Item");
    btnAddCart->setObjectName("darkBtn");
    connect(btnAddCart, &QPushButton::clicked, this, &SalesPage::onAddToCart);

    formGrid->addWidget(new QLabel("Customer:"), 0, 0);
    formGrid->addWidget(m_custCombo, 0, 1);
    formGrid->addWidget(new QLabel("Payment:"), 0, 2);
    formGrid->addWidget(m_payCombo, 0, 3);
    formGrid->addWidget(new QLabel("Product:"), 1, 0);
    formGrid->addWidget(m_prodCombo, 1, 1, 1, 2);
    auto* qtyRow = new QHBoxLayout();
    qtyRow->addWidget(m_qtySpin);
    qtyRow->addWidget(btnAddCart);
    formGrid->addLayout(qtyRow, 1, 3);
    leftLay->addLayout(formGrid);

    m_cartTable = new QTableWidget(0, 5);
    m_cartTable->setHorizontalHeaderLabels({"ID", "Product", "Qty", "Rate (PKR)", "Line Total"});
    Theme::styleTable(m_cartTable);
    leftLay->addWidget(m_cartTable, 1);

    auto* cartBtns = new QHBoxLayout();
    auto* btnRem = new QPushButton("Remove Selected Item");
    btnRem->setObjectName("outlineBtn");
    connect(btnRem, &QPushButton::clicked, this, &SalesPage::onRemoveCartItem);
    cartBtns->addWidget(btnRem);
    cartBtns->addStretch();

    m_discSpin = new QDoubleSpinBox();
    m_discSpin->setRange(0, 50);
    m_discSpin->setSuffix("%");
    connect(m_discSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SalesPage::recalculateTotals);

    m_taxSpin = new QDoubleSpinBox();
    m_taxSpin->setRange(0, 30);
    m_taxSpin->setSuffix("%");
    connect(m_taxSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SalesPage::recalculateTotals);

    cartBtns->addWidget(new QLabel("Discount:"));
    cartBtns->addWidget(m_discSpin);
    cartBtns->addWidget(new QLabel("Tax:"));
    cartBtns->addWidget(m_taxSpin);
    leftLay->addLayout(cartBtns);

    m_notesEdit = new QLineEdit();
    m_notesEdit->setPlaceholderText("Delivery site or invoice notes...");
    leftLay->addWidget(m_notesEdit);

    auto* footRow = new QHBoxLayout();
    m_totalLabel = new QLabel("Grand Total: PKR 0");
    m_totalLabel->setStyleSheet("color: #161920; font-size: 16px; font-weight: 800;");
    auto* btnConfirm = new QPushButton("Confirm Sale & Deduct Stock");
    btnConfirm->setObjectName("primaryBtn");
    connect(btnConfirm, &QPushButton::clicked, this, &SalesPage::onConfirmSale);
    footRow->addWidget(m_totalLabel);
    footRow->addStretch();
    footRow->addWidget(btnConfirm);
    leftLay->addLayout(footRow);

    split->addWidget(leftCard, 3);

    // RIGHT: Invoice History & Preview
    auto* rightCard = new QFrame();
    rightCard->setObjectName("card");
    auto* rightLay = new QVBoxLayout(rightCard);
    rightLay->setContentsMargins(14, 12, 14, 12);
    rightLay->setSpacing(10);

    auto* hRow = new QHBoxLayout();
    auto* hTitle = new QLabel("Sales Invoices History");
    hTitle->setObjectName("sectionTitle");
    auto* btnExp = new QPushButton("Export Invoice (.txt)");
    btnExp->setObjectName("outlineBtn");
    connect(btnExp, &QPushButton::clicked, this, &SalesPage::onExportInvoice);
    hRow->addWidget(hTitle);
    hRow->addStretch();
    hRow->addWidget(btnExp);
    rightLay->addLayout(hRow);

    m_invoicesTable = new QTableWidget(0, 5);
    m_invoicesTable->setHorizontalHeaderLabels({"Invoice ID", "Date", "Customer", "Payment", "Grand Total"});
    Theme::styleTable(m_invoicesTable);
    connect(m_invoicesTable, &QTableWidget::itemSelectionChanged, this, &SalesPage::onInvoiceSelected);
    rightLay->addWidget(m_invoicesTable, 1);

    auto* pTitle = new QLabel("Invoice Preview");
    pTitle->setObjectName("sectionTitle");
    rightLay->addWidget(pTitle);

    m_invoicePreview = new QPlainTextEdit();
    m_invoicePreview->setReadOnly(true);
    m_invoicePreview->setFont(QFont("Consolas", 9));
    rightLay->addWidget(m_invoicePreview, 1);

    split->addWidget(rightCard, 2);
    root->addLayout(split, 1);

    refresh();
}

void SalesPage::refresh() {
    m_custCombo->clear();
    const auto& custs = m_system->customers();
    for (std::size_t i = 0; i < custs.size(); ++i) {
        m_custCombo->addItem(QString("%1 - %2").arg(QString::fromStdString(custs[i].id), QString::fromStdString(custs[i].name)),
                             QString::fromStdString(custs[i].id));
    }

    m_prodCombo->clear();
    auto prods = m_system->allProducts();
    for (std::size_t i = 0; i < prods.size(); ++i) {
        const auto& p = prods[i];
        m_prodCombo->addItem(
            QString("%1 — %2 (Avail: %3 | PKR %4)")
                .arg(QString::fromStdString(p.id), QString::fromStdString(p.name))
                .arg(p.quantity).arg(p.sellingPrice, 0, 'f', 0),
            QString::fromStdString(p.id));
    }

    const auto& sales = m_system->salesInvoices();
    m_invoicesTable->setRowCount(static_cast<int>(sales.size()));
    for (std::size_t i = 0; i < sales.size(); ++i) {
        const auto& inv = sales[sales.size() - 1 - i];
        int r = static_cast<int>(i);
        m_invoicesTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(inv.invoiceId)));
        m_invoicesTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(inv.invoiceDate)));
        m_invoicesTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(inv.customerName)));
        m_invoicesTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(inv.paymentMethod)));
        m_invoicesTable->setItem(r, 4, new QTableWidgetItem(Theme::formatPKR(inv.grandTotal)));
    }
    m_invoicesTable->resizeColumnsToContents();
    if (m_invoicesTable->rowCount() > 0 && m_invoicePreview->toPlainText().isEmpty()) {
        m_invoicesTable->selectRow(0);
    }
}

void SalesPage::onAddToCart() {
    if (m_prodCombo->count() == 0) return;
    std::string pid = m_prodCombo->currentData().toString().toStdString();
    Product p;
    if (!m_system->findProductById(pid, p)) return;
    int qty = m_qtySpin->value();
    if (qty > p.quantity) {
        QMessageBox::warning(this, "Insufficient Stock",
                             QString("Only %1 %2 available for %3.").arg(p.quantity).arg(QString::fromStdString(p.unit), QString::fromStdString(p.name)));
        return;
    }

    SaleItem item;
    item.productId = p.id;
    item.productName = p.name;
    item.unit = p.unit;
    item.quantity = qty;
    item.unitPrice = p.sellingPrice;
    item.lineTotal = p.sellingPrice * qty;
    m_cart.pushBack(item);

    int r = m_cartTable->rowCount();
    m_cartTable->insertRow(r);
    m_cartTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(item.productId)));
    m_cartTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(item.productName)));
    m_cartTable->setItem(r, 2, new QTableWidgetItem(QString::number(item.quantity)));
    m_cartTable->setItem(r, 3, new QTableWidgetItem(QString::number(item.unitPrice, 'f', 0)));
    m_cartTable->setItem(r, 4, new QTableWidgetItem(Theme::formatPKR(item.lineTotal)));
    m_cartTable->resizeColumnsToContents();
    recalculateTotals();
}

void SalesPage::onRemoveCartItem() {
    int r = m_cartTable->currentRow();
    if (r < 0 || static_cast<std::size_t>(r) >= m_cart.size()) return;
    m_cart.removeAt(static_cast<std::size_t>(r));
    m_cartTable->removeRow(r);
    recalculateTotals();
}

void SalesPage::recalculateTotals() {
    double sub = 0.0;
    for (std::size_t i = 0; i < m_cart.size(); ++i) sub += m_cart[i].lineTotal;
    double afterDisc = sub * (1.0 - m_discSpin->value() / 100.0);
    double grand = afterDisc * (1.0 + m_taxSpin->value() / 100.0);
    m_totalLabel->setText("Grand Total: " + Theme::formatPKR(grand));
}

void SalesPage::onConfirmSale() {
    if (m_cart.empty()) {
        QMessageBox::information(this, "Empty Cart", "Add at least one product to the invoice first.");
        return;
    }
    SaleInvoice inv;
    inv.invoiceId = m_system->generateNextInvoiceId();
    inv.customerId = m_custCombo->currentData().toString().toStdString();
    int cIdx = m_custCombo->currentIndex();
    inv.customerName = (cIdx >= 0 && static_cast<std::size_t>(cIdx) < m_system->customers().size())
                           ? m_system->customers()[cIdx].name : "Walk-In Customer";
    inv.items = m_cart;
    inv.discountPercent = m_discSpin->value();
    inv.taxPercent = m_taxSpin->value();
    inv.paymentMethod = m_payCombo->currentText().toStdString();
    inv.notes = m_notesEdit->text().trimmed().toStdString();

    std::string err;
    if (!m_system->createSaleInvoice(inv, err)) {
        QMessageBox::warning(this, "Sale Failed", QString::fromStdString(err));
        return;
    }

    m_cart.clear();
    m_cartTable->setRowCount(0);
    m_notesEdit->clear();
    recalculateTotals();

    emit dataChanged();
    if (m_invoicesTable->rowCount() > 0) m_invoicesTable->selectRow(0);
    QMessageBox::information(this, "Invoice Confirmed",
                             QString("Invoice %1 generated and inventory updated automatically!").arg(QString::fromStdString(inv.invoiceId)));
}

void SalesPage::onInvoiceSelected() {
    int r = m_invoicesTable->currentRow();
    if (r < 0) return;
    std::string invId = m_invoicesTable->item(r, 0)->text().toStdString();
    const auto& sales = m_system->salesInvoices();
    for (std::size_t i = 0; i < sales.size(); ++i) {
        if (sales[i].invoiceId == invId) {
            m_invoicePreview->setPlainText(QString::fromStdString(m_system->formatInvoiceText(sales[i])));
            return;
        }
    }
}

void SalesPage::onExportInvoice() {
    if (m_invoicePreview->toPlainText().isEmpty()) return;
    QString path = QFileDialog::getSaveFileName(this, "Export Invoice", "ISLAMABADINTERIOR_Invoice.txt", "Text Files (*.txt)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&f);
        out << m_invoicePreview->toPlainText();
        QMessageBox::information(this, "Exported", "Invoice saved to " + path);
    }
}

} // namespace i2
