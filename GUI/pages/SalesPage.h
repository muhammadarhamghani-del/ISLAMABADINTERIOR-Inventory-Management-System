#pragma once

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class SalesPage : public QWidget {
    Q_OBJECT
public:
    explicit SalesPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onAddToCart();
    void onRemoveCartItem();
    void onConfirmSale();
    void onInvoiceSelected();
    void onExportInvoice();
    void recalculateTotals();

private:
    InventorySystem* m_system;
    DynamicArray<SaleItem> m_cart;

    QComboBox* m_custCombo = nullptr;
    QComboBox* m_payCombo = nullptr;
    QComboBox* m_prodCombo = nullptr;
    QSpinBox* m_qtySpin = nullptr;
    QDoubleSpinBox* m_discSpin = nullptr;
    QDoubleSpinBox* m_taxSpin = nullptr;
    QLineEdit* m_notesEdit = nullptr;
    QLabel* m_totalLabel = nullptr;

    QTableWidget* m_cartTable = nullptr;
    QTableWidget* m_invoicesTable = nullptr;
    QPlainTextEdit* m_invoicePreview = nullptr;
};

} // namespace i2
