#pragma once

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class PurchasesPage : public QWidget {
    Q_OBJECT
public:
    explicit PurchasesPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onProductChanged();
    void onCreateOrder();
    void onConfirmNextFIFO();
    void onConfirmSelected();
    void onCancelSelected();

private:
    InventorySystem* m_system;
    QComboBox* m_supCombo = nullptr;
    QComboBox* m_prodCombo = nullptr;
    QSpinBox* m_qtySpin = nullptr;
    QDoubleSpinBox* m_costSpin = nullptr;
    QLineEdit* m_notesEdit = nullptr;
    QTableWidget* m_pendingTable = nullptr;
    QTableWidget* m_historyTable = nullptr;
};

} // namespace i2
