#pragma once

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class ProductsPage : public QWidget {
    Q_OBJECT
public:
    explicit ProductsPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onAddProduct();
    void onEditProduct();
    void onDeleteProduct();
    void onAddCategory();
    void onHashLookup();
    void onApplyFilterAndSort();

private:
    void populateTable(const DynamicArray<Product>& list);
    bool openProductDialog(Product& product, bool isEdit);

    InventorySystem* m_system;
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_categoryFilter = nullptr;
    QComboBox* m_sortAlgoCombo = nullptr;
    QComboBox* m_sortFieldCombo = nullptr;
    QComboBox* m_sortDirCombo = nullptr;
    QLabel* m_statusLabel = nullptr;
    QTableWidget* m_table = nullptr;
};

} // namespace i2
