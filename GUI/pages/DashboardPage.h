#pragma once

#include <QLabel>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"
#include "../widgets/VisualWidgets.h"

namespace i2 {

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void navigateRequested(int pageIndex);

private:
    InventorySystem* m_system;
    QLabel* m_valProducts = nullptr;
    QLabel* m_subProducts = nullptr;
    QLabel* m_valUnits = nullptr;
    QLabel* m_valStockValue = nullptr;
    QLabel* m_valRevenue = nullptr;
    QLabel* m_subRevenue = nullptr;
    QLabel* m_valLowStock = nullptr;
    QLabel* m_valPendingPO = nullptr;

    CategoryBarChartWidget* m_chart = nullptr;
    QTableWidget* m_lowStockTable = nullptr;
    QTableWidget* m_recentMovTable = nullptr;
};

} // namespace i2
