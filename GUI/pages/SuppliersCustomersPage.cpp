#include "SuppliersCustomersPage.h"
#include "../Theme.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace i2 {

// ================= SUPPLIERS PAGE =================

SuppliersPage::SuppliersPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* top = new QHBoxLayout();
    auto* title = new QLabel("Supplier Directory Management");
    title->setObjectName("pageTitle");
    top->addWidget(title);
    top->addStretch();

    auto* btnAdd = new QPushButton("+ Add Supplier");
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, &SuppliersPage::onAdd);
    auto* btnEdit = new QPushButton("Edit Selected");
    btnEdit->setObjectName("darkBtn");
    connect(btnEdit, &QPushButton::clicked, this, &SuppliersPage::onEdit);
    auto* btnDel = new QPushButton("Delete Selected");
    btnDel->setObjectName("dangerBtn");
    connect(btnDel, &QPushButton::clicked, this, &SuppliersPage::onDelete);

    top->addWidget(btnAdd);
    top->addWidget(btnEdit);
    top->addWidget(btnDel);
    root->addLayout(top);

    m_search = new QLineEdit();
    m_search->setPlaceholderText("Filter suppliers by ID, name, city, or categories...");
    connect(m_search, &QLineEdit::textChanged, this, &SuppliersPage::refresh);
    root->addWidget(m_search);

    m_table = new QTableWidget(0, 7);
    m_table->setHorizontalHeaderLabels({"ID", "Supplier Name", "Contact Person", "Phone", "Email", "City", "Categories Supplied"});
    Theme::styleTable(m_table);
    root->addWidget(m_table, 1);

    refresh();
}

void SuppliersPage::refresh() {
    QString q = m_search->text().trimmed().toLower();
    const auto& list = m_system->suppliers();
    m_table->setRowCount(0);
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& s = list[i];
        QString combined = QString("%1 %2 %3 %4 %5").arg(
            QString::fromStdString(s.id), QString::fromStdString(s.name),
            QString::fromStdString(s.contactPerson), QString::fromStdString(s.city),
            QString::fromStdString(s.categoriesSupplied)).toLower();
        if (!q.isEmpty() && !combined.contains(q)) continue;
        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(s.id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(s.name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(s.contactPerson)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(s.phone)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(s.email)));
        m_table->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(s.city)));
        m_table->setItem(r, 6, new QTableWidgetItem(QString::fromStdString(s.categoriesSupplied)));
    }
    m_table->resizeColumnsToContents();
}

bool SuppliersPage::openDialog(Supplier& s, bool isEdit) {
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Edit Supplier" : "Add Supplier");
    dlg.setMinimumWidth(420);
    auto* form = new QFormLayout(&dlg);

    auto* idE = new QLineEdit(QString::fromStdString(s.id)); idE->setReadOnly(isEdit);
    auto* nameE = new QLineEdit(QString::fromStdString(s.name));
    auto* contactE = new QLineEdit(QString::fromStdString(s.contactPerson));
    auto* phoneE = new QLineEdit(QString::fromStdString(s.phone));
    auto* emailE = new QLineEdit(QString::fromStdString(s.email));
    auto* cityE = new QLineEdit(QString::fromStdString(s.city));
    auto* catsE = new QLineEdit(QString::fromStdString(s.categoriesSupplied));

    form->addRow("Supplier ID:", idE);
    form->addRow("Company Name:", nameE);
    form->addRow("Contact Person:", contactE);
    form->addRow("Phone:", phoneE);
    form->addRow("Email:", emailE);
    form->addRow("City:", cityE);
    form->addRow("Categories Supplied:", catsE);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return false;
    s.id = idE->text().trimmed().toStdString();
    s.name = nameE->text().trimmed().toStdString();
    s.contactPerson = contactE->text().trimmed().toStdString();
    s.phone = phoneE->text().trimmed().toStdString();
    s.email = emailE->text().trimmed().toStdString();
    s.city = cityE->text().trimmed().toStdString();
    s.categoriesSupplied = catsE->text().trimmed().toStdString();
    return true;
}

void SuppliersPage::onAdd() {
    Supplier s;
    s.id = m_system->generateNextSupplierId();
    s.city = "Islamabad";
    if (!openDialog(s, false)) return;
    std::string err;
    if (!m_system->addSupplier(s, err)) {
        QMessageBox::warning(this, "Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void SuppliersPage::onEdit() {
    int r = m_table->currentRow();
    if (r < 0) return;
    std::string id = m_table->item(r, 0)->text().toStdString();
    const auto& list = m_system->suppliers();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) {
            Supplier copy = list[i];
            if (!openDialog(copy, true)) return;
            std::string err;
            m_system->updateSupplier(copy, err);
            emit dataChanged();
            return;
        }
    }
}

void SuppliersPage::onDelete() {
    int r = m_table->currentRow();
    if (r < 0) return;
    QString id = m_table->item(r, 0)->text();
    if (QMessageBox::question(this, "Delete Supplier", "Delete supplier " + id + "?") != QMessageBox::Yes) return;
    std::string err;
    m_system->deleteSupplier(id.toStdString(), err);
    emit dataChanged();
}

// ================= CUSTOMERS PAGE =================

CustomersPage::CustomersPage(InventorySystem* system, QWidget* parent)
    : QWidget(parent), m_system(system) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto* top = new QHBoxLayout();
    auto* title = new QLabel("Customer & Client Management");
    title->setObjectName("pageTitle");
    top->addWidget(title);
    top->addStretch();

    auto* btnAdd = new QPushButton("+ Add Customer");
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, &CustomersPage::onAdd);
    auto* btnEdit = new QPushButton("Edit Selected");
    btnEdit->setObjectName("darkBtn");
    connect(btnEdit, &QPushButton::clicked, this, &CustomersPage::onEdit);
    auto* btnDel = new QPushButton("Delete Selected");
    btnDel->setObjectName("dangerBtn");
    connect(btnDel, &QPushButton::clicked, this, &CustomersPage::onDelete);

    top->addWidget(btnAdd);
    top->addWidget(btnEdit);
    top->addWidget(btnDel);
    root->addLayout(top);

    m_search = new QLineEdit();
    m_search->setPlaceholderText("Filter customers by ID, name, phone, address, or type...");
    connect(m_search, &QLineEdit::textChanged, this, &CustomersPage::refresh);
    root->addWidget(m_search);

    m_table = new QTableWidget(0, 7);
    m_table->setHorizontalHeaderLabels({"ID", "Customer Name", "Type", "Phone", "Email", "Address", "Total Spend (PKR)"});
    Theme::styleTable(m_table);
    root->addWidget(m_table, 1);

    refresh();
}

void CustomersPage::refresh() {
    QString q = m_search->text().trimmed().toLower();
    const auto& list = m_system->customers();
    const auto& sales = m_system->salesInvoices();
    m_table->setRowCount(0);
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& c = list[i];
        QString combined = QString("%1 %2 %3 %4 %5").arg(
            QString::fromStdString(c.id), QString::fromStdString(c.name),
            QString::fromStdString(c.phone), QString::fromStdString(c.address),
            QString::fromStdString(c.customerType)).toLower();
        if (!q.isEmpty() && !combined.contains(q)) continue;

        double spend = 0.0;
        for (std::size_t j = 0; j < sales.size(); ++j) {
            if (sales[j].customerId == c.id) spend += sales[j].grandTotal;
        }

        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(c.id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(c.name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(c.customerType)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(c.phone)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(c.email)));
        m_table->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(c.address)));
        m_table->setItem(r, 6, new QTableWidgetItem(Theme::formatPKR(spend)));
    }
    m_table->resizeColumnsToContents();
}

bool CustomersPage::openDialog(Customer& c, bool isEdit) {
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Edit Customer" : "Add Customer");
    dlg.setMinimumWidth(420);
    auto* form = new QFormLayout(&dlg);

    auto* idE = new QLineEdit(QString::fromStdString(c.id)); idE->setReadOnly(isEdit);
    auto* nameE = new QLineEdit(QString::fromStdString(c.name));
    auto* typeC = new QComboBox();
    typeC->addItems({"Retail", "Contractor", "Interior Designer", "Wholesale"});
    typeC->setCurrentText(QString::fromStdString(c.customerType.empty() ? "Retail" : c.customerType));
    auto* phoneE = new QLineEdit(QString::fromStdString(c.phone));
    auto* emailE = new QLineEdit(QString::fromStdString(c.email));
    auto* addrE = new QLineEdit(QString::fromStdString(c.address));

    form->addRow("Customer ID:", idE);
    form->addRow("Full Name / Company:", nameE);
    form->addRow("Customer Type:", typeC);
    form->addRow("Phone:", phoneE);
    form->addRow("Email:", emailE);
    form->addRow("Address:", addrE);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return false;
    c.id = idE->text().trimmed().toStdString();
    c.name = nameE->text().trimmed().toStdString();
    c.customerType = typeC->currentText().toStdString();
    c.phone = phoneE->text().trimmed().toStdString();
    c.email = emailE->text().trimmed().toStdString();
    c.address = addrE->text().trimmed().toStdString();
    return true;
}

void CustomersPage::onAdd() {
    Customer c;
    c.id = m_system->generateNextCustomerId();
    c.customerType = "Retail";
    if (!openDialog(c, false)) return;
    std::string err;
    if (!m_system->addCustomer(c, err)) {
        QMessageBox::warning(this, "Error", QString::fromStdString(err));
        return;
    }
    emit dataChanged();
}

void CustomersPage::onEdit() {
    int r = m_table->currentRow();
    if (r < 0) return;
    std::string id = m_table->item(r, 0)->text().toStdString();
    const auto& list = m_system->customers();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) {
            Customer copy = list[i];
            if (!openDialog(copy, true)) return;
            std::string err;
            m_system->updateCustomer(copy, err);
            emit dataChanged();
            return;
        }
    }
}

void CustomersPage::onDelete() {
    int r = m_table->currentRow();
    if (r < 0) return;
    QString id = m_table->item(r, 0)->text();
    if (QMessageBox::question(this, "Delete Customer", "Delete customer " + id + "?") != QMessageBox::Yes) return;
    std::string err;
    m_system->deleteCustomer(id.toStdString(), err);
    emit dataChanged();
}

} // namespace i2
