#pragma once

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QTableWidget>
#include <QWidget>
#include "../../Source_Code/core/InventorySystem.h"
#include "../widgets/VisualWidgets.h"

namespace i2 {

class DataStructuresPage : public QWidget {
    Q_OBJECT
public:
    explicit DataStructuresPage(InventorySystem* system, QWidget* parent = nullptr);
    void refresh();
    void setActiveTab(int index);

signals:
    void dataChanged();

private slots:
    // Linked List tab
    void onListSearch();
    // Hash Table tab
    void onHashSearchCompare();
    // Queue tab
    void onQueuePeek();
    void onQueueDequeue();
    // BST tab
    void onBSTModeChanged(int index);
    void onBSTRangeSearch();
    void onBSTTraversal(int orderType);
    // Sorting tab
    void onRunSortingBenchmark();

private:
    InventorySystem* m_system;
    QTabWidget* m_tabs = nullptr;

    // Tab 1: Singly Linked List
    LinkedListVisualizerWidget* m_listViz = nullptr;
    QLineEdit* m_llSearchEdit = nullptr;
    QLabel* m_llResultLabel = nullptr;

    // Tab 2: Hash Table
    QLineEdit* m_htSearchEdit = nullptr;
    QLabel* m_htMetricsLabel = nullptr;
    QLabel* m_htResultLabel = nullptr;
    QTableWidget* m_htTable = nullptr;

    // Tab 3: Queue
    QueueVisualizerWidget* m_queueViz = nullptr;
    QLabel* m_queueStatusLabel = nullptr;

    // Tab 4: BST
    BSTVisualizerWidget* m_bstViz = nullptr;
    QComboBox* m_bstModeCombo = nullptr;
    QDoubleSpinBox* m_bstMinSpin = nullptr;
    QDoubleSpinBox* m_bstMaxSpin = nullptr;
    QLabel* m_bstStatsLabel = nullptr;
    QPlainTextEdit* m_bstOutput = nullptr;

    // Tab 5: Sorting & Big-O
    QComboBox* m_sortFieldCombo = nullptr;
    QComboBox* m_sortDirCombo = nullptr;
    QTableWidget* m_sortMetricsTable = nullptr;
    QTableWidget* m_sortedPreviewTable = nullptr;
    QTableWidget* m_bigOTable = nullptr;
};

} // namespace i2
