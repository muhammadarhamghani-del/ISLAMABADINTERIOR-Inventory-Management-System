#pragma once

#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"

namespace i2 {

class LowStockPage : public QWidget {
    Q_OBJECT
public:
    explicit LowStockPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

signals:
    void dataChanged();

private slots:
    void onQuickReorder();

private:
    InventorySystem* m_system;
    QLabel* m_summaryLabel = nullptr;
    QTableWidget* m_table = nullptr;
};

class ReportsPage : public QWidget {
    Q_OBJECT
public:
    explicit ReportsPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();

private slots:
    void onReportTypeChanged();
    void onExportCsv();
    void onExportHtml();

private:
    InventorySystem* m_system;
    QComboBox* m_reportCombo = nullptr;
    QLabel* m_kpiSummary = nullptr;
    QTableWidget* m_table = nullptr;
};

} // namespace i2
