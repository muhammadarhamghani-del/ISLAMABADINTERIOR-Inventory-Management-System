#pragma once

#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class InventoryPage : public QWidget {
    Q_OBJECT
public:
    explicit InventoryPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onApplyStockAdjustment();

private:
    InventorySystem* m_system;
    QComboBox* m_prodCombo = nullptr;
    QComboBox* m_typeCombo = nullptr;
    QSpinBox* m_qtySpin = nullptr;
    QLineEdit* m_refEdit = nullptr;
    QLineEdit* m_reasonEdit = nullptr;
    QTableWidget* m_logTable = nullptr;
};

} // namespace i2
