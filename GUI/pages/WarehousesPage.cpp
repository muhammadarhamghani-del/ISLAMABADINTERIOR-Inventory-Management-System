#include "WarehousesPage.h"
#include "../Theme.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace i2 {

WarehousesPage::WarehousesPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(14);

    auto* topRow = new QHBoxLayout();
    auto* title = new QLabel("Warehouse & Storage Location Management");
    title->setObjectName("pageTitle");
    topRow->addWidget(title);
    topRow->addStretch();

    auto* btnAdd = new QPushButton("+ Add Warehouse");
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, &WarehousesPage::onAddWarehouse);

    auto* btnEdit = new QPushButton("Edit Selected");
    btnEdit->setObjectName("darkBtn");
    connect(btnEdit, &QPushButton::clicked, this, &WarehousesPage::onEditWarehouse);

    auto* btnDel = new QPushButton("Delete Selected");
    btnDel->setObjectName("dangerBtn");
    connect(btnDel, &QPushButton::clicked, this, &WarehousesPage::onDeleteWarehouse);

    topRow->addWidget(btnAdd);
    topRow->addWidget(btnEdit);
    topRow->addWidget(btnDel);
    root->addLayout(topRow);

    m_table = new QTableWidget(0, 8);
    m_table->setHorizontalHeaderLabels({
        "Warehouse ID", "Name", "Location", "Manager", "Capacity (Units)", "Used Units", "Utilization", "Stock Value (PKR)"
    });
    Theme::styleTable(m_table);
    root->addWidget(m_table, 2);

    // Warehouse Stock Relocation Card
    auto* trCard = new QFrame();
    trCard->setObjectName("card");
    auto* trLay = new QVBoxLayout(trCard);
    trLay->setContentsMargins(16, 12, 16, 12);
    auto* trTitle = new QLabel("Relocate Product Between Warehouses");
    trTitle->setObjectName("sectionTitle");
    trLay->addWidget(trTitle);

    auto* row = new QHBoxLayout();
    m_prodCombo = new QComboBox();
    m_targetWhCombo = new QComboBox();
    m_transferNotes = new QLineEdit();
    m_transferNotes->setPlaceholderText("Transfer reason (e.g., Moving stock to G-11 showroom)...");
    auto* btnTransfer = new QPushButton("Transfer Product");
    btnTransfer->setObjectName("primaryBtn");
    connect(btnTransfer, &QPushButton::clicked, this, &WarehousesPage::onTransferProduct);

    row->addWidget(new QLabel("Product:"));
    row->addWidget(m_prodCombo, 2);
    row->addWidget(new QLabel("Target Warehouse:"));
    row->addWidget(m_targetWhCombo, 1);
    row->addWidget(m_transferNotes, 2);
    row->addWidget(btnTransfer);
    trLay->addLayout(row);
    root->addWidget(trCard);

    refresh();
}

void WarehousesPage::refresh() {
    const auto& whs = m_system->warehouses();
    m_table->setRowCount(static_cast<int>(whs.size()));
    m_targetWhCombo->clear();

    for (std::size_t i = 0; i < whs.size(); ++i) {
        const auto& w = whs[i];
        int used = m_system->warehouseUsedUnits(w.id);
        double val = m_system->warehouseStockValue(w.id);
        double pct = (w.capacityUnits > 0) ? (100.0 * used / w.capacityUnits) : 0.0;

        int r = static_cast<int>(i);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(w.id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(w.name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(w.location)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(w.manager)));
        m_table->setItem(r, 4, new QTableWidgetItem(Theme::formatNumber(w.capacityUnits)));
        m_table->setItem(r, 5, new QTableWidgetItem(Theme::formatNumber(used)));
        m_table->setItem(r, 6, new QTableWidgetItem(QString("%1%").arg(pct, 0, 'f', 1)));
        m_table->setItem(r, 7, new QTableWidgetItem(Theme::formatPKR(val)));

        m_targetWhCombo->addItem(QString("%1 - %2").arg(QString::fromStdString(w.id), QString::fromStdString(w.name)),
                                 QString::fromStdString(w.id));
    }
    m_table->resizeColumnsToContents();

    m_prodCombo->clear();
    auto prods = m_system->allProducts();
    for (std::size_t i = 0; i < prods.size(); ++i) {
        m_prodCombo->addItem(
            QString("%1 — %2 [%3]").arg(QString::fromStdString(prods[i].id),
                                        QString::fromStdString(prods[i].name),
                                        QString::fromStdString(prods[i].warehouseId)),
            QString::fromStdString(prods[i].id));
    }
}

bool WarehousesPage::openWarehouseDialog(Warehouse& wh, bool isEdit) {
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Edit Warehouse" : "Add Warehouse");
    dlg.setMinimumWidth(420);
    auto* form = new QFormLayout(&dlg);

    auto* idEdit = new QLineEdit(QString::fromStdString(wh.id));
    idEdit->setReadOnly(isEdit);
    auto* nameEdit = new QLineEdit(QString::fromStdString(wh.name));
    auto* locEdit = new QLineEdit(QString::fromStdString(wh.location));
    auto* mgrEdit = new QLineEdit(QString::fromStdString(wh.manager));
    auto* capSpin = new QSpinBox();
    capSpin->setRange(100, 1000000);
    capSpin->setValue(wh.capacityUnits);
    auto* notesEdit = new QLineEdit(QString::fromStdString(wh.notes));

    form->addRow("Warehouse ID:", idEdit);
    form->addRow("Name:", nameEdit);
    form->addRow("Location:", locEdit);
    form->addRow("Manager:", mgrEdit);
    form->addRow("Capacity (Units):", capSpin);
    form->addRow("Notes:", notesEdit);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return false;
    wh.id = idEdit->text().trimmed().toStdString();
    wh.name = nameEdit->text().trimmed().toStdString();
    wh.location = locEdit->text().trimmed().toStdString();
    wh.manager = mgrEdit->text().trimmed().toStdString();
    wh.capacityUnits = capSpin->value();
    wh.notes = notesEdit->text().trimmed().toStdString();
    return true;
}

void WarehousesPage::onAddWarehouse() {
    Warehouse wh;
    wh.id = m_system->generateNextWarehouseId();
    wh.capacityUnits = 5000;
    if (!openWarehouseDialog(wh, false)) return;
    std::string err;
    if (!m_system->addWarehouse(wh, err)) {
        QMessageBox::warning(this, "Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void WarehousesPage::onEditWarehouse() {
    int row = m_table->currentRow();
    if (row < 0) return;
    std::string id = m_table->item(row, 0)->text().toStdString();
    const auto& whs = m_system->warehouses();
    for (std::size_t i = 0; i < whs.size(); ++i) {
        if (whs[i].id == id) {
            Warehouse copy = whs[i];
            if (!openWarehouseDialog(copy, true)) return;
            std::string err;
            m_system->updateWarehouse(copy, err);
            emit dataChanged();
            return;
        }
    }
}

void WarehousesPage::onDeleteWarehouse() {
    int row = m_table->currentRow();
    if (row < 0) return;
    QString id = m_table->item(row, 0)->text();
    if (QMessageBox::question(this, "Delete Warehouse", "Delete warehouse " + id + "?") != QMessageBox::Yes) return;
    std::string err;
    m_system->deleteWarehouse(id.toStdString(), err);
    emit dataChanged();
}

void WarehousesPage::onTransferProduct() {
    if (m_prodCombo->count() == 0 || m_targetWhCombo->count() == 0) return;
    std::string prodId = m_prodCombo->currentData().toString().toStdString();
    std::string targetWh = m_targetWhCombo->currentData().toString().toStdString();
    std::string notes = m_transferNotes->text().trimmed().toStdString();
    std::string err;
    if (!m_system->transferWarehouse(prodId, targetWh, notes, err)) {
        QMessageBox::warning(this, "Transfer Failed", QString::fromStdString(err));
        return;
    }
    m_transferNotes->clear();
    QMessageBox::information(this, "Transfer Complete", "Product relocated to " + QString::fromStdString(targetWh));
    emit dataChanged();
}

} // namespace i2
