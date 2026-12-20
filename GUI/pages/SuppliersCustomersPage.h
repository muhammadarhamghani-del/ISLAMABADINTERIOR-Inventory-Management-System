#pragma once

#include <QLineEdit>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class SuppliersPage : public QWidget {
    Q_OBJECT
public:
    explicit SuppliersPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

private:
    bool openDialog(Supplier& s, bool isEdit);
    InventorySystem* m_system;
    QLineEdit* m_search = nullptr;
    QTableWidget* m_table = nullptr;
};

class CustomersPage : public QWidget {
    Q_OBJECT
public:
    explicit CustomersPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

private:
    bool openDialog(Customer& c, bool isEdit);
    InventorySystem* m_system;
    QLineEdit* m_search = nullptr;
    QTableWidget* m_table = nullptr;
};

} // namespace i2
