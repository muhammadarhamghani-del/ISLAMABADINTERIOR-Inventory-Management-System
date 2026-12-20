#include "ProductsPage.h"
#include "../Theme.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace i2 {

ProductsPage::ProductsPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    // Header
    auto* topRow = new QHBoxLayout();
    auto* title = new QLabel("Product Catalog Management");
    title->setObjectName("pageTitle");
    topRow->addWidget(title);
    topRow->addStretch();

    auto* btnAddCat = new QPushButton("+ Custom Category");
    btnAddCat->setObjectName("outlineBtn");
    connect(btnAddCat, &QPushButton::clicked, this, &ProductsPage::onAddCategory);

    auto* btnAdd = new QPushButton("+ Add Product");
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, &ProductsPage::onAddProduct);

    auto* btnEdit = new QPushButton("Edit Selected");
    btnEdit->setObjectName("darkBtn");
    connect(btnEdit, &QPushButton::clicked, this, &ProductsPage::onEditProduct);

    auto* btnDel = new QPushButton("Delete Selected");
    btnDel->setObjectName("dangerBtn");
    connect(btnDel, &QPushButton::clicked, this, &ProductsPage::onDeleteProduct);

    topRow->addWidget(btnAddCat);
    topRow->addWidget(btnAdd);
    topRow->addWidget(btnEdit);
    topRow->addWidget(btnDel);
    root->addLayout(topRow);

    // Search, Filter & Custom Sort Toolbar
    auto* filterCard = new QFrame();
    filterCard->setObjectName("card");
    auto* filterLay = new QHBoxLayout(filterCard);
    filterLay->setContentsMargins(12, 10, 12, 10);
    filterLay->setSpacing(8);

    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText("Search by Product ID, Name, Supplier, or Dimensions...");
    connect(m_searchEdit, &QLineEdit::textChanged, this, &ProductsPage::onApplyFilterAndSort);

    auto* btnHash = new QPushButton("Hash O(1) Lookup");
    btnHash->setObjectName("primaryBtn");
    btnHash->setToolTip("Exact Product ID lookup using custom HashTable");
    connect(btnHash, &QPushButton::clicked, this, &ProductsPage::onHashLookup);

    m_categoryFilter = new QComboBox();
    m_categoryFilter->setMinimumWidth(190);
    connect(m_categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProductsPage::onApplyFilterAndSort);

    m_sortAlgoCombo = new QComboBox();
    m_sortAlgoCombo->addItems({"Default (LinkedList)", "Bubble Sort", "Selection Sort", "Insertion Sort", "BST In-Order"});
    connect(m_sortAlgoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProductsPage::onApplyFilterAndSort);

    m_sortFieldCombo = new QComboBox();
    m_sortFieldCombo->addItems({"Selling Price", "Quantity", "Name", "Product ID"});
    connect(m_sortFieldCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProductsPage::onApplyFilterAndSort);

    m_sortDirCombo = new QComboBox();
    m_sortDirCombo->addItems({"Asc", "Desc"});
    connect(m_sortDirCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProductsPage::onApplyFilterAndSort);

    filterLay->addWidget(m_searchEdit, 2);
    filterLay->addWidget(btnHash);
    filterLay->addWidget(new QLabel("Category:"));
    filterLay->addWidget(m_categoryFilter);
    filterLay->addWidget(new QLabel("Sort:"));
    filterLay->addWidget(m_sortAlgoCombo);
    filterLay->addWidget(m_sortFieldCombo);
    filterLay->addWidget(m_sortDirCombo);
    root->addWidget(filterCard);

    m_statusLabel = new QLabel("Ready.");
    m_statusLabel->setStyleSheet("color: #475569; font-size: 12px; font-weight: 600;");
    root->addWidget(m_statusLabel);

    // Table
    m_table = new QTableWidget(0, 12);
    m_table->setHorizontalHeaderLabels({
        "ID", "Product Name", "Category", "Dimensions", "Thickness",
        "Unit", "Purchase (PKR)", "Selling (PKR)", "Supplier", "Warehouse", "Qty", "Status"
    });
    Theme::styleTable(m_table);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onEditProduct(); });
    root->addWidget(m_table, 1);

    refresh();
}

void ProductsPage::refresh() {
    QString prevCat = m_categoryFilter->currentText();
    m_categoryFilter->blockSignals(true);
    m_categoryFilter->clear();
    m_categoryFilter->addItem("All Categories");
    const auto& cats = m_system->categories();
    for (std::size_t i = 0; i < cats.size(); ++i) {
        m_categoryFilter->addItem(QString::fromStdString(cats[i]));
    }
    int idx = m_categoryFilter->findText(prevCat);
    m_categoryFilter->setCurrentIndex(idx >= 0 ? idx : 0);
    m_categoryFilter->blockSignals(false);

    onApplyFilterAndSort();
}

void ProductsPage::onApplyFilterAndSort() {
    std::string q = m_searchEdit->text().toStdString();
    std::string cat = m_categoryFilter->currentText().toStdString();
    DynamicArray<Product> list = m_system->searchProducts(q, cat);

    int algo = m_sortAlgoCombo->currentIndex();
    int fieldIdx = m_sortFieldCombo->currentIndex();
    bool asc = (m_sortDirCombo->currentIndex() == 0);

    SortField field = SortField::SellingPrice;
    if (fieldIdx == 1) field = SortField::Quantity;
    else if (fieldIdx == 2) field = SortField::Name;
    else if (fieldIdx == 3) field = SortField::ID;

    QString info = QString("Showing %1 products").arg(list.size());
    if (algo == 1) {
        auto m = SortingAlgorithms::bubbleSort(list, field, asc);
        info += QString(" | Bubble Sort: %1 comparisons, %2 swaps (%3 us)")
                    .arg(m.comparisons).arg(m.swaps).arg(m.elapsedMicroseconds, 0, 'f', 1);
    } else if (algo == 2) {
        auto m = SortingAlgorithms::selectionSort(list, field, asc);
        info += QString(" | Selection Sort: %1 comparisons, %2 swaps (%3 us)")
                    .arg(m.comparisons).arg(m.swaps).arg(m.elapsedMicroseconds, 0, 'f', 1);
    } else if (algo == 3) {
        auto m = SortingAlgorithms::insertionSort(list, field, asc);
        info += QString(" | Insertion Sort: %1 comparisons, %2 shifts (%3 us)")
                    .arg(m.comparisons).arg(m.swaps).arg(m.elapsedMicroseconds, 0, 'f', 1);
    } else if (algo == 4) {
        m_system->setBSTMode(field == SortField::Quantity ? BSTKeyMode::ByQuantity : BSTKeyMode::ByPrice);
        list = m_system->productBST().inOrder();
        info = QString("Showing %1 products via BST In-Order Traversal (%2)")
                   .arg(list.size())
                   .arg(field == SortField::Quantity ? "By Quantity" : "By Selling Price");
    }

    m_statusLabel->setText(info);
    populateTable(list);
}

void ProductsPage::populateTable(const DynamicArray<Product>& list) {
    m_table->setRowCount(static_cast<int>(list.size()));
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& p = list[i];
        int r = static_cast<int>(i);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(p.id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(p.name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(p.category)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(p.dimensions)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(p.thickness)));
        m_table->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(p.unit)));
        m_table->setItem(r, 6, new QTableWidgetItem(QString::number(p.purchasePrice, 'f', 0)));
        m_table->setItem(r, 7, new QTableWidgetItem(QString::number(p.sellingPrice, 'f', 0)));
        m_table->setItem(r, 8, new QTableWidgetItem(QString::fromStdString(p.supplierName)));
        m_table->setItem(r, 9, new QTableWidgetItem(QString::fromStdString(p.warehouseId)));
        m_table->setItem(r, 10, new QTableWidgetItem(QString::number(p.quantity)));

        QString st = p.isOutOfStock() ? "Out of Stock" : (p.isLowStock() ? "Low Stock" : "In Stock");
        auto* stItem = new QTableWidgetItem(st);
        stItem->setForeground(p.isOutOfStock() ? QColor("#DC2626") : (p.isLowStock() ? QColor("#D97706") : QColor("#059669")));
        QFont f = stItem->font();
        f.setBold(true);
        stItem->setFont(f);
        m_table->setItem(r, 11, stItem);
    }
    m_table->resizeColumnsToContents();
}

void ProductsPage::onHashLookup() {
    QString key = m_searchEdit->text().trimmed();
    if (key.isEmpty()) {
        QMessageBox::information(this, "Hash Table Lookup", "Enter a Product ID (e.g., PRD-1001) in the search box first.");
        return;
    }
    Product found;
    int hashSteps = 0;
    std::size_t bucket = 0;
    bool ok = m_system->findProductById(key.toStdString(), found, &hashSteps, &bucket);
    if (!ok) {
        QMessageBox::warning(this, "Not Found", QString("Product ID '%1' not found in HashTable (checked bucket #%2 in %3 step(s)).")
                                 .arg(key).arg(bucket).arg(hashSteps));
        return;
    }
    int listSteps = 0;
    Product dummy;
    m_system->findProductLinear(key.toStdString(), dummy, &listSteps);

    DynamicArray<Product> single;
    single.pushBack(found);
    populateTable(single);
    m_statusLabel->setText(QString("HashTable O(1) Lookup: Found %1 in Bucket #%2 (%3 step(s)) vs LinkedList Linear Search (%4 steps)")
                               .arg(QString::fromStdString(found.id)).arg(bucket).arg(hashSteps).arg(listSteps));
}

bool ProductsPage::openProductDialog(Product& p, bool isEdit) {
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Edit Product" : "Add New Product");
    dlg.setMinimumWidth(460);
    auto* form = new QFormLayout(&dlg);
    form->setSpacing(10);

    auto* idEdit = new QLineEdit(QString::fromStdString(p.id));
    idEdit->setReadOnly(isEdit);
    auto* nameEdit = new QLineEdit(QString::fromStdString(p.name));
    auto* catCombo = new QComboBox();
    catCombo->setEditable(true);
    const auto& cats = m_system->categories();
    for (std::size_t i = 0; i < cats.size(); ++i) catCombo->addItem(QString::fromStdString(cats[i]));
    catCombo->setCurrentText(QString::fromStdString(p.category));

    auto* dimEdit = new QLineEdit(QString::fromStdString(p.dimensions));
    auto* thickEdit = new QLineEdit(QString::fromStdString(p.thickness));
    auto* unitCombo = new QComboBox();
    unitCombo->setEditable(true);
    unitCombo->addItems({"Sheet", "Panel", "Roll", "Box", "Sq.Ft", "Door Set", "Kit", "Pack", "Piece"});
    unitCombo->setCurrentText(QString::fromStdString(p.unit.empty() ? "Sheet" : p.unit));

    auto* buySpin = new QDoubleSpinBox();
    buySpin->setRange(0, 10000000);
    buySpin->setPrefix("PKR ");
    buySpin->setValue(p.purchasePrice);

    auto* sellSpin = new QDoubleSpinBox();
    sellSpin->setRange(0, 10000000);
    sellSpin->setPrefix("PKR ");
    sellSpin->setValue(p.sellingPrice);

    auto* supCombo = new QComboBox();
    const auto& sups = m_system->suppliers();
    for (std::size_t i = 0; i < sups.size(); ++i) {
        supCombo->addItem(QString("%1 - %2").arg(QString::fromStdString(sups[i].id), QString::fromStdString(sups[i].name)),
                          QString::fromStdString(sups[i].id));
        if (sups[i].id == p.supplierId) supCombo->setCurrentIndex(static_cast<int>(i));
    }

    auto* whCombo = new QComboBox();
    const auto& whs = m_system->warehouses();
    for (std::size_t i = 0; i < whs.size(); ++i) {
        whCombo->addItem(QString("%1 - %2").arg(QString::fromStdString(whs[i].id), QString::fromStdString(whs[i].name)),
                         QString::fromStdString(whs[i].id));
        if (whs[i].id == p.warehouseId) whCombo->setCurrentIndex(static_cast<int>(i));
    }

    auto* qtySpin = new QSpinBox();
    qtySpin->setRange(0, 1000000);
    qtySpin->setValue(p.quantity);

    auto* minSpin = new QSpinBox();
    minSpin->setRange(0, 100000);
    minSpin->setValue(p.minStockLevel);

    form->addRow("Product ID:", idEdit);
    form->addRow("Product Name:", nameEdit);
    form->addRow("Category:", catCombo);
    form->addRow("Dimensions:", dimEdit);
    form->addRow("Thickness:", thickEdit);
    form->addRow("Unit:", unitCombo);
    form->addRow("Purchase Price:", buySpin);
    form->addRow("Selling Price:", sellSpin);
    form->addRow("Supplier:", supCombo);
    form->addRow("Warehouse:", whCombo);
    form->addRow("Available Quantity:", qtySpin);
    form->addRow("Min Stock Alert Level:", minSpin);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return false;

    p.id = idEdit->text().trimmed().toStdString();
    p.name = nameEdit->text().trimmed().toStdString();
    p.category = catCombo->currentText().trimmed().toStdString();
    p.dimensions = dimEdit->text().trimmed().toStdString();
    p.thickness = thickEdit->text().trimmed().toStdString();
    p.unit = unitCombo->currentText().trimmed().toStdString();
    p.purchasePrice = buySpin->value();
    p.sellingPrice = sellSpin->value();
    p.supplierId = supCombo->currentData().toString().toStdString();
    int sIdx = supCombo->currentIndex();
    p.supplierName = (sIdx >= 0 && static_cast<std::size_t>(sIdx) < sups.size()) ? sups[sIdx].name : "General Supplier";
    p.warehouseId = whCombo->currentData().toString().toStdString();
    p.quantity = qtySpin->value();
    p.minStockLevel = minSpin->value();
    return true;
}

void ProductsPage::onAddProduct() {
    Product p;
    p.id = m_system->generateNextProductId();
    p.dimensions = "4 x 8 ft";
    p.thickness = "12 mm";
    p.minStockLevel = 15;
    if (!openProductDialog(p, false)) return;

    std::string err;
    if (!m_system->addProduct(p, err)) {
        QMessageBox::warning(this, "Validation Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void ProductsPage::onEditProduct() {
    int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Edit Product", "Please select a product row first.");
        return;
    }
    std::string id = m_table->item(row, 0)->text().toStdString();
    Product p;
    if (!m_system->findProductById(id, p)) return;
    if (!openProductDialog(p, true)) return;

    std::string err;
    if (!m_system->updateProduct(p, err)) {
        QMessageBox::warning(this, "Update Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void ProductsPage::onDeleteProduct() {
    int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Delete Product", "Please select a product row to delete.");
        return;
    }
    QString id = m_table->item(row, 0)->text();
    QString name = m_table->item(row, 1)->text();
    if (QMessageBox::question(this, "Confirm Delete",
                              QString("Delete product %1 (%2) from LinkedList, HashTable, and BST?").arg(id, name)) != QMessageBox::Yes) {
        return;
    }
    std::string err;
    if (!m_system->deleteProduct(id.toStdString(), err)) {
        QMessageBox::warning(this, "Delete Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void ProductsPage::onAddCategory() {
    bool ok = false;
    QString cat = QInputDialog::getText(this, "Add Custom Category", "New Category Name:", QLineEdit::Normal, "", &ok);
    if (!ok || cat.trimmed().isEmpty()) return;
    std::string err;
    if (!m_system->addCategory(cat.trimmed().toStdString(), err)) {
        QMessageBox::warning(this, "Category Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

} // namespace i2
