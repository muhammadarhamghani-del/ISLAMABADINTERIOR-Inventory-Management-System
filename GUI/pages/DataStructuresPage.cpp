#include "DataStructuresPage.h"
#include "../Theme.h"

#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace i2 {

DataStructuresPage::DataStructuresPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* title = new QLabel("Live Data Structures & Algorithms Demonstration");
    title->setObjectName("pageTitle");
    auto* sub = new QLabel("100% Custom C++17 Implementations (Zero STL Containers) — Operating Live on ISLAMABADINTERIOR Inventory Data");
    sub->setStyleSheet("color: #6B7280; font-size: 12px;");
    root->addWidget(title);
    root->addWidget(sub);

    m_tabs = new QTabWidget();

    // ==================== TAB 1: SINGLY LINKED LIST ====================
    {
        auto* tab = new QWidget();
        auto* lay = new QVBoxLayout(tab);
        lay->setContentsMargins(14, 14, 14, 14);
        lay->setSpacing(10);

        auto* ctrl = new QHBoxLayout();
        m_llSearchEdit = new QLineEdit("PRD-1010");
        m_llSearchEdit->setPlaceholderText("Enter Product ID (e.g., PRD-1010)...");
        auto* btnSearch = new QPushButton("Linear Search O(n)");
        btnSearch->setObjectName("primaryBtn");
        connect(btnSearch, &QPushButton::clicked, this, &DataStructuresPage::onListSearch);
        ctrl->addWidget(new QLabel("Search Product ID in Linked List:"));
        ctrl->addWidget(m_llSearchEdit, 1);
        ctrl->addWidget(btnSearch);
        lay->addLayout(ctrl);

        m_llResultLabel = new QLabel("Click 'Linear Search' to trace node-by-node traversal from HEAD.");
        m_llResultLabel->setStyleSheet("background-color: #1E222B; color: #F2B830; padding: 10px 14px; border-radius: 6px; font-weight: 700;");
        lay->addWidget(m_llResultLabel);

        auto* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setMinimumHeight(160);
        m_listViz = new LinkedListVisualizerWidget();
        scroll->setWidget(m_listViz);
        lay->addWidget(scroll, 1);

        auto* note = new QLabel(
            "Implementation: Source_Code/datastructures/SinglyLinkedList.h\n"
            "• Structure: ListNode<Product> { Product data; ListNode* next; } with head & tail pointers.\n"
            "• Complexity: Insert Head O(1) | Insert Tail O(1) | Search/Update/Delete O(n) | Space O(n).");
        note->setStyleSheet("color: #334155; background: #F8FAFC; padding: 10px; border: 1px solid #E2E6EE; border-radius: 6px;");
        lay->addWidget(note);
        m_tabs->addTab(tab, "1. Singly Linked List");
    }

    // ==================== TAB 2: HASH TABLE ====================
    {
        auto* tab = new QWidget();
        auto* lay = new QVBoxLayout(tab);
        lay->setContentsMargins(14, 14, 14, 14);
        lay->setSpacing(10);

        auto* ctrl = new QHBoxLayout();
        m_htSearchEdit = new QLineEdit("PRD-1018");
        m_htSearchEdit->setPlaceholderText("Enter Product ID (e.g., PRD-1018)...");
        auto* btnCmp = new QPushButton("Hash Lookup vs Linked List Scan");
        btnCmp->setObjectName("primaryBtn");
        connect(btnCmp, &QPushButton::clicked, this, &DataStructuresPage::onHashSearchCompare);
        ctrl->addWidget(new QLabel("Product ID Key:"));
        ctrl->addWidget(m_htSearchEdit, 1);
        ctrl->addWidget(btnCmp);
        lay->addLayout(ctrl);

        m_htMetricsLabel = new QLabel();
        m_htMetricsLabel->setStyleSheet("background-color: #1E222B; color: #F2B830; padding: 10px 14px; border-radius: 6px; font-weight: 700;");
        lay->addWidget(m_htMetricsLabel);

        m_htResultLabel = new QLabel("Hash Function: h(key) = Sum(char * 31^i) % bucketCapacity  |  Collision Strategy: Separate Chaining");
        m_htResultLabel->setStyleSheet("color: #0F766E; font-weight: 700; padding: 4px;");
        lay->addWidget(m_htResultLabel);

        m_htTable = new QTableWidget(0, 3);
        m_htTable->setHorizontalHeaderLabels({"Bucket Index", "Chain Length", "Stored Product IDs (Separate Chaining)"});
        Theme::styleTable(m_htTable);
        lay->addWidget(m_htTable, 1);

        m_tabs->addTab(tab, "2. Hash Table");
    }

    // ==================== TAB 3: FIFO QUEUE ====================
    {
        auto* tab = new QWidget();
        auto* lay = new QVBoxLayout(tab);
        lay->setContentsMargins(14, 14, 14, 14);
        lay->setSpacing(10);

        auto* ctrl = new QHBoxLayout();
        auto* btnPeek = new QPushButton("Peek Front Order O(1)");
        btnPeek->setObjectName("darkBtn");
        connect(btnPeek, &QPushButton::clicked, this, &DataStructuresPage::onQueuePeek);

        auto* btnDeq = new QPushButton("Dequeue & Receive Next Order O(1)");
        btnDeq->setObjectName("primaryBtn");
        connect(btnDeq, &QPushButton::clicked, this, &DataStructuresPage::onQueueDequeue);

        ctrl->addWidget(btnPeek);
        ctrl->addWidget(btnDeq);
        ctrl->addStretch();
        lay->addLayout(ctrl);

        m_queueStatusLabel = new QLabel();
        m_queueStatusLabel->setStyleSheet("background-color: #1E222B; color: #F2B830; padding: 10px 14px; border-radius: 6px; font-weight: 700;");
        lay->addWidget(m_queueStatusLabel);

        auto* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setMinimumHeight(170);
        m_queueViz = new QueueVisualizerWidget();
        scroll->setWidget(m_queueViz);
        lay->addWidget(scroll, 1);

        auto* note = new QLabel(
            "Implementation: Source_Code/datastructures/OrderQueue.h\n"
            "• Structure: Linked-node FIFO Queue with frontNode & rearNode pointers.\n"
            "• Real Business Integration: Pending Purchase Orders enter at REAR and are received from FRONT, automatically updating inventory.");
        note->setStyleSheet("color: #334155; background: #F8FAFC; padding: 10px; border: 1px solid #E2E6EE; border-radius: 6px;");
        lay->addWidget(note);
        m_tabs->addTab(tab, "3. Queue (FIFO)");
    }

    // ==================== TAB 4: BINARY SEARCH TREE ====================
    {
        auto* tab = new QWidget();
        auto* lay = new QVBoxLayout(tab);
        lay->setContentsMargins(14, 14, 14, 14);
        lay->setSpacing(10);

        auto* ctrl = new QHBoxLayout();
        m_bstModeCombo = new QComboBox();
        m_bstModeCombo->addItems({"Organize BST by Selling Price (PKR)", "Organize BST by Available Quantity"});
        connect(m_bstModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DataStructuresPage::onBSTModeChanged);

        m_bstMinSpin = new QDoubleSpinBox();
        m_bstMinSpin->setRange(0, 1000000);
        m_bstMinSpin->setValue(1000);
        m_bstMaxSpin = new QDoubleSpinBox();
        m_bstMaxSpin->setRange(0, 1000000);
        m_bstMaxSpin->setValue(4000);

        auto* btnRange = new QPushButton("Range Search");
        btnRange->setObjectName("primaryBtn");
        connect(btnRange, &QPushButton::clicked, this, &DataStructuresPage::onBSTRangeSearch);

        auto* btnIn = new QPushButton("In-Order");
        btnIn->setObjectName("outlineBtn");
        connect(btnIn, &QPushButton::clicked, this, [this]() { onBSTTraversal(0); });
        auto* btnPre = new QPushButton("Pre-Order");
        btnPre->setObjectName("outlineBtn");
        connect(btnPre, &QPushButton::clicked, this, [this]() { onBSTTraversal(1); });
        auto* btnPost = new QPushButton("Post-Order");
        btnPost->setObjectName("outlineBtn");
        connect(btnPost, &QPushButton::clicked, this, [this]() { onBSTTraversal(2); });

        ctrl->addWidget(m_bstModeCombo);
        ctrl->addWidget(new QLabel("Min:"));
        ctrl->addWidget(m_bstMinSpin);
        ctrl->addWidget(new QLabel("Max:"));
        ctrl->addWidget(m_bstMaxSpin);
        ctrl->addWidget(btnRange);
        ctrl->addWidget(btnIn);
        ctrl->addWidget(btnPre);
        ctrl->addWidget(btnPost);
        lay->addLayout(ctrl);

        m_bstStatsLabel = new QLabel();
        m_bstStatsLabel->setStyleSheet("background-color: #1E222B; color: #F2B830; padding: 8px 14px; border-radius: 6px; font-weight: 700;");
        lay->addWidget(m_bstStatsLabel);

        m_bstViz = new BSTVisualizerWidget();
        lay->addWidget(m_bstViz, 2);

        m_bstOutput = new QPlainTextEdit();
        m_bstOutput->setReadOnly(true);
        m_bstOutput->setMaximumHeight(110);
        m_bstOutput->setFont(QFont("Consolas", 9));
        lay->addWidget(m_bstOutput, 1);

        m_tabs->addTab(tab, "4. Binary Search Tree");
    }

    // ==================== TAB 5: SORTING & BIG-O ANALYSIS ====================
    {
        auto* tab = new QWidget();
        auto* lay = new QVBoxLayout(tab);
        lay->setContentsMargins(14, 14, 14, 14);
        lay->setSpacing(10);

        auto* ctrl = new QHBoxLayout();
        m_sortFieldCombo = new QComboBox();
        m_sortFieldCombo->addItems({"Selling Price", "Available Quantity", "Product Name", "Product ID"});
        m_sortDirCombo = new QComboBox();
        m_sortDirCombo->addItems({"Ascending", "Descending"});
        auto* btnRun = new QPushButton("Run All 3 Custom Sorts & Benchmark");
        btnRun->setObjectName("primaryBtn");
        connect(btnRun, &QPushButton::clicked, this, &DataStructuresPage::onRunSortingBenchmark);

        ctrl->addWidget(new QLabel("Sort Field:"));
        ctrl->addWidget(m_sortFieldCombo);
        ctrl->addWidget(new QLabel("Order:"));
        ctrl->addWidget(m_sortDirCombo);
        ctrl->addWidget(btnRun);
        ctrl->addStretch();
        lay->addLayout(ctrl);

        auto* lblBench = new QLabel("Live Sorting Benchmark Results (Measured on Current Inventory)");
        lblBench->setObjectName("sectionTitle");
        lay->addWidget(lblBench);

        m_sortMetricsTable = new QTableWidget(3, 8);
        m_sortMetricsTable->setHorizontalHeaderLabels({
            "Algorithm", "Comparisons", "Swaps / Shifts", "Time (us)", "Best Case", "Average Case", "Worst Case", "Space"
        });
        Theme::styleTable(m_sortMetricsTable);
        m_sortMetricsTable->setMaximumHeight(140);
        lay->addWidget(m_sortMetricsTable);

        auto* lblBigO = new QLabel("Complete Big-O Complexity Matrix — All Project Data Structures");
        lblBigO->setObjectName("sectionTitle");
        lay->addWidget(lblBigO);

        m_bigOTable = new QTableWidget(5, 6);
        m_bigOTable->setHorizontalHeaderLabels({
            "Data Structure", "Role in ISLAMABADINTERIOR", "Insert", "Search", "Delete", "Space"
        });
        Theme::styleTable(m_bigOTable);
        const char* rows[5][6] = {
            {"Singly Linked List", "Master sequential product storage", "O(1) Head/Tail", "O(n)", "O(n)", "O(n)"},
            {"Hash Table (Chaining)", "Fast exact Product ID lookup", "O(1) avg / O(n) worst", "O(1) avg / O(n) worst", "O(1) avg / O(n) worst", "O(n + m)"},
            {"Queue (FIFO Linked)", "Pending Purchase Orders pipeline", "O(1) Enqueue", "O(n)", "O(1) Dequeue", "O(n)"},
            {"Binary Search Tree", "Ordered products by Price / Qty", "O(log n) avg / O(n) worst", "O(log n) avg / O(n) worst", "O(log n) avg / O(n) worst", "O(n)"},
            {"Dynamic Array", "Custom contiguous container", "O(1) amortized", "O(n) / O(1) index", "O(n)", "O(n)"}
        };
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 6; ++c) {
                m_bigOTable->setItem(r, c, new QTableWidgetItem(rows[r][c]));
            }
        }
        m_bigOTable->resizeColumnsToContents();
        lay->addWidget(m_bigOTable, 1);

        m_tabs->addTab(tab, "5. Sorting && Big-O");
    }

    root->addWidget(m_tabs, 1);
    refresh();
}

void DataStructuresPage::setActiveTab(int index) {
    if (index >= 0 && index < m_tabs->count()) {
        m_tabs->setCurrentIndex(index);
    }
}

void DataStructuresPage::refresh() {
    // 1. Linked List
    m_listViz->setList(m_system->productLinkedList());

    // 2. Hash Table
    const auto& ht = m_system->productHashTable();
    m_htMetricsLabel->setText(
        QString("HashTable Status — Stored Items: %1  |  Buckets: %2  |  Occupied: %3  |  Load Factor: %4  |  Collisions: %5")
            .arg(ht.size()).arg(ht.capacity()).arg(ht.occupiedBuckets())
            .arg(ht.loadFactor(), 0, 'f', 2).arg(ht.collisionCount()));
    m_htTable->setRowCount(0);
    for (std::size_t b = 0; b < ht.capacity(); ++b) {
        auto keys = ht.bucketKeys(b);
        if (keys.empty()) continue;
        QStringList keyList;
        for (std::size_t k = 0; k < keys.size(); ++k) keyList << QString::fromStdString(keys[k]);
        int r = m_htTable->rowCount();
        m_htTable->insertRow(r);
        m_htTable->setItem(r, 0, new QTableWidgetItem(QString("Bucket [%1]").arg(b)));
        m_htTable->setItem(r, 1, new QTableWidgetItem(QString::number(keys.size())));
        m_htTable->setItem(r, 2, new QTableWidgetItem(keyList.join("  ->  ") + "  ->  NULL"));
    }
    m_htTable->resizeColumnsToContents();

    // 3. Queue
    const auto& q = m_system->pendingOrderQueue();
    m_queueViz->setQueue(q);
    m_queueStatusLabel->setText(QString("Pending Orders Queue Size: %1  |  Policy: FIFO (First-In, First-Out)").arg(q.size()));

    // 4. BST
    const auto& bst = m_system->productBST();
    m_bstViz->setBST(&bst);
    Product minP, maxP;
    bool hasMin = bst.findMin(minP);
    bool hasMax = bst.findMax(maxP);
    QString stats = QString("BST Nodes: %1  |  Height: %2").arg(bst.size()).arg(bst.height());
    if (hasMin && hasMax) {
        if (bst.mode() == BSTKeyMode::ByPrice) {
            stats += QString("  |  Min Price: %1 (%2)  |  Max Price: %3 (%4)")
                         .arg(Theme::formatPKR(minP.sellingPrice), QString::fromStdString(minP.id),
                              Theme::formatPKR(maxP.sellingPrice), QString::fromStdString(maxP.id));
        } else {
            stats += QString("  |  Min Qty: %1 (%2)  |  Max Qty: %3 (%4)")
                         .arg(minP.quantity).arg(QString::fromStdString(minP.id))
                         .arg(maxP.quantity).arg(QString::fromStdString(maxP.id));
        }
    }
    m_bstStatsLabel->setText(stats);
    onBSTTraversal(0);

    // 5. Sorting Benchmark
    onRunSortingBenchmark();
}

void DataStructuresPage::onListSearch() {
    QString key = m_llSearchEdit->text().trimmed();
    Product p;
    int steps = 0;
    bool found = m_system->findProductLinear(key.toStdString(), p, &steps);
    m_listViz->setList(m_system->productLinkedList(), found ? QString::fromStdString(p.id) : "");
    if (found) {
        m_llResultLabel->setText(
            QString("FOUND %1 (%2) in %3 sequential node traversal step(s) — Time Complexity: O(n)")
                .arg(QString::fromStdString(p.id), QString::fromStdString(p.name)).arg(steps));
    } else {
        m_llResultLabel->setText(QString("NOT FOUND '%1' after traversing all %2 nodes — Time Complexity: O(n)")
                                     .arg(key).arg(steps));
    }
}

void DataStructuresPage::onHashSearchCompare() {
    QString key = m_htSearchEdit->text().trimmed();
    Product hp, lp;
    int hashSteps = 0, listSteps = 0;
    std::size_t bucket = 0;
    bool okH = m_system->findProductById(key.toStdString(), hp, &hashSteps, &bucket);
    m_system->findProductLinear(key.toStdString(), lp, &listSteps);

    if (okH) {
        m_htResultLabel->setText(
            QString("FOUND %1 (%2) | HashTable: Bucket #%3 in %4 step(s) [O(1) avg]  vs  SinglyLinkedList: %5 steps [O(n)]")
                .arg(QString::fromStdString(hp.id), QString::fromStdString(hp.name))
                .arg(bucket).arg(hashSteps).arg(listSteps));
    } else {
        m_htResultLabel->setText(
            QString("NOT FOUND '%1' | HashTable checked Bucket #%2 (%3 step(s)) vs LinkedList (%4 steps)")
                .arg(key).arg(bucket).arg(hashSteps).arg(listSteps));
    }
}

void DataStructuresPage::onQueuePeek() {
    PurchaseOrder po;
    if (!m_system->pendingOrderQueue().peek(po)) {
        m_queueStatusLabel->setText("Queue is EMPTY — nothing to peek.");
        return;
    }
    m_queueStatusLabel->setText(
        QString("PEEK FRONT [O(1)]: %1 | Product: %2 | Qty: %3 | Supplier: %4")
            .arg(QString::fromStdString(po.orderId), QString::fromStdString(po.productName))
            .arg(po.quantity).arg(QString::fromStdString(po.supplierName)));
}

void DataStructuresPage::onQueueDequeue() {
    PurchaseOrder confirmed;
    std::string err;
    if (!m_system->confirmNextPendingOrder(confirmed, err)) {
        QMessageBox::information(this, "Queue Empty", QString::fromStdString(err));
        return;
    }
    m_queueStatusLabel->setText(
        QString("DEQUEUED [O(1)]: Confirmed %1 (+%2 units of %3 added to inventory!)")
            .arg(QString::fromStdString(confirmed.orderId))
            .arg(confirmed.quantity)
            .arg(QString::fromStdString(confirmed.productName)));
    emit dataChanged();
}

void DataStructuresPage::onBSTModeChanged(int index) {
    m_system->setBSTMode(index == 0 ? BSTKeyMode::ByPrice : BSTKeyMode::ByQuantity);
    if (index == 0) {
        m_bstMinSpin->setValue(1000);
        m_bstMaxSpin->setValue(4000);
    } else {
        m_bstMinSpin->setValue(0);
        m_bstMaxSpin->setValue(50);
    }
    refresh();
}

void DataStructuresPage::onBSTRangeSearch() {
    double lo = m_bstMinSpin->value();
    double hi = m_bstMaxSpin->value();
    int steps = 0;
    auto matches = m_system->productBST().searchByKeyRange(lo, hi, &steps);
    QStringList lines;
    lines << QString("BST Range Search [%1 .. %2] — Visited %3 node(s), Found %4 product(s):")
                 .arg(lo, 0, 'f', 0).arg(hi, 0, 'f', 0).arg(steps).arg(matches.size());
    for (std::size_t i = 0; i < matches.size(); ++i) {
        lines << QString("  • %1 | %2 | Price: PKR %3 | Qty: %4")
                     .arg(QString::fromStdString(matches[i].id), QString::fromStdString(matches[i].name))
                     .arg(matches[i].sellingPrice, 0, 'f', 0).arg(matches[i].quantity);
    }
    m_bstOutput->setPlainText(lines.join("\n"));
}

void DataStructuresPage::onBSTTraversal(int orderType) {
    DynamicArray<Product> arr;
    QString label;
    if (orderType == 0) { arr = m_system->productBST().inOrder(); label = "In-Order (Sorted Ascending)"; }
    else if (orderType == 1) { arr = m_system->productBST().preOrder(); label = "Pre-Order (Root-Left-Right)"; }
    else { arr = m_system->productBST().postOrder(); label = "Post-Order (Left-Right-Root)"; }

    QStringList tokens;
    bool byPrice = (m_system->productBST().mode() == BSTKeyMode::ByPrice);
    for (std::size_t i = 0; i < arr.size(); ++i) {
        QString val = byPrice ? QString("PKR %1").arg(arr[i].sellingPrice, 0, 'f', 0)
                              : QString("Qty %1").arg(arr[i].quantity);
        tokens << QString("%1(%2)").arg(QString::fromStdString(arr[i].id), val);
    }
    m_bstOutput->setPlainText(QString("BST %1 Traversal [%2 nodes]:\n%3").arg(label).arg(arr.size()).arg(tokens.join(" -> ")));
}

void DataStructuresPage::onRunSortingBenchmark() {
    auto base = m_system->allProducts();
    SortField field = SortField::SellingPrice;
    int fIdx = m_sortFieldCombo->currentIndex();
    if (fIdx == 1) field = SortField::Quantity;
    else if (fIdx == 2) field = SortField::Name;
    else if (fIdx == 3) field = SortField::ID;
    bool asc = (m_sortDirCombo->currentIndex() == 0);

    DynamicArray<Product> a1 = base, a2 = base, a3 = base;
    SortMetrics results[3] = {
        SortingAlgorithms::bubbleSort(a1, field, asc),
        SortingAlgorithms::selectionSort(a2, field, asc),
        SortingAlgorithms::insertionSort(a3, field, asc)
    };

    for (int r = 0; r < 3; ++r) {
        const auto& m = results[r];
        m_sortMetricsTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(m.algorithmName)));
        m_sortMetricsTable->setItem(r, 1, new QTableWidgetItem(QString::number(m.comparisons)));
        m_sortMetricsTable->setItem(r, 2, new QTableWidgetItem(QString::number(m.swaps)));
        m_sortMetricsTable->setItem(r, 3, new QTableWidgetItem(QString::number(m.elapsedMicroseconds, 'f', 2)));
        m_sortMetricsTable->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(m.bestCase)));
        m_sortMetricsTable->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(m.averageCase)));
        m_sortMetricsTable->setItem(r, 6, new QTableWidgetItem(QString::fromStdString(m.worstCase)));
        m_sortMetricsTable->setItem(r, 7, new QTableWidgetItem(QString::fromStdString(m.spaceComplexity)));
    }
    m_sortMetricsTable->resizeColumnsToContents();
}

} // namespace i2
