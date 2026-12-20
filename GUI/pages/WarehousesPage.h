#pragma once

#include <QComboBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class WarehousesPage : public QWidget {
    Q_OBJECT
public:
    explicit WarehousesPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onAddWarehouse();
    void onEditWarehouse();
    void onDeleteWarehouse();
    void onTransferProduct();

private:
    bool openWarehouseDialog(Warehouse& wh, bool isEdit);

    InventorySystem* m_system;
    QTableWidget* m_table = nullptr;
    QComboBox* m_prodCombo = nullptr;
    QComboBox* m_targetWhCombo = nullptr;
    QLineEdit* m_transferNotes = nullptr;
};

} // namespace i2
