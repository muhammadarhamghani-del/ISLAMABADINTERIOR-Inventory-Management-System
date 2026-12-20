#pragma once

#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QString>
#include <QTableWidget>
#include <QVBoxLayout>

namespace i2 {

namespace Theme {

inline QString formatPKR(double amount) {
    QLocale loc(QLocale::English, QLocale::UnitedStates);
    return QString("PKR %1").arg(loc.toString(amount, 'f', 0));
}

inline QString formatNumber(int n) {
    QLocale loc(QLocale::English, QLocale::UnitedStates);
    return loc.toString(n);
}

inline void styleTable(QTableWidget* table) {
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(34);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setMinimumSectionSize(82);
    table->setShowGrid(false);
    table->setSortingEnabled(false);
}

inline QFrame* createKpiCard(const QString& title, const QString& value,
                             const QString& subtitle, const QString& accentHex,
                             QLabel** outValueLabel = nullptr,
                             QLabel** outSubLabel = nullptr) {
    auto* card = new QFrame();
    card->setObjectName("kpiCard");
    card->setStyleSheet(QString(
        "QFrame#kpiCard {"
        "  background-color: #FFFFFF;"
        "  border: 1px solid #E2E6EE;"
        "  border-top: 4px solid %1;"
        "  border-radius: 10px;"
        "  padding: 12px 14px;"
        "}").arg(accentHex));

    auto* lay = new QVBoxLayout(card);
    lay->setSpacing(4);
    lay->setContentsMargins(6, 4, 6, 4);

    auto* lblTitle = new QLabel(title.toUpper());
    lblTitle->setStyleSheet("color: #6B7280; font-size: 11px; font-weight: 700; letter-spacing: 0.6px;");

    auto* lblVal = new QLabel(value);
    lblVal->setStyleSheet("color: #161920; font-size: 22px; font-weight: 800;");

    auto* lblSub = new QLabel(subtitle);
    lblSub->setStyleSheet("color: #6B7280; font-size: 11px;");

    lay->addWidget(lblTitle);
    lay->addWidget(lblVal);
    lay->addWidget(lblSub);

    if (outValueLabel) *outValueLabel = lblVal;
    if (outSubLabel) *outSubLabel = lblSub;
    return card;
}

inline QString appStylesheet() {
    return R"(
        QMainWindow, QDialog {
            background-color: #F4F6F9;
            color: #1E222B;
            font-family: "Segoe UI", "Inter", Arial, sans-serif;
            font-size: 13px;
        }
        QFrame#sidebar {
            background-color: #161920;
            border-right: 1px solid #262B36;
        }
        QFrame#topbar {
            background-color: #FFFFFF;
            border-bottom: 1px solid #E2E6EE;
        }
        QPushButton#navBtn {
            background-color: transparent;
            color: #C4CAD4;
            text-align: left;
            padding: 10px 16px;
            border: none;
            border-left: 3px solid transparent;
            border-radius: 0px;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton#navBtn:hover {
            background-color: #222733;
            color: #FFFFFF;
        }
        QPushButton#navBtn[active="true"] {
            background-color: #252B38;
            color: #F2B830;
            border-left: 4px solid #F2B830;
            font-weight: 700;
        }
        QFrame#card {
            background-color: #FFFFFF;
            border: 1px solid #E2E6EE;
            border-radius: 10px;
        }
        QLabel#pageTitle {
            color: #161920;
            font-size: 20px;
            font-weight: 800;
        }
        QLabel#sectionTitle {
            color: #1E222B;
            font-size: 14px;
            font-weight: 700;
        }
        QPushButton#primaryBtn {
            background-color: #F2B830;
            color: #161920;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-weight: 700;
            font-size: 13px;
        }
        QPushButton#primaryBtn:hover {
            background-color: #E0A41C;
        }
        QPushButton#primaryBtn:pressed {
            background-color: #C99114;
        }
        QPushButton#darkBtn {
            background-color: #1E222B;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-weight: 600;
            font-size: 13px;
        }
        QPushButton#darkBtn:hover {
            background-color: #2C3240;
        }
        QPushButton#dangerBtn {
            background-color: #DC2626;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 14px;
            font-weight: 600;
        }
        QPushButton#dangerBtn:hover {
            background-color: #B91C1C;
        }
        QPushButton#outlineBtn {
            background-color: #FFFFFF;
            color: #1E222B;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton#outlineBtn:hover {
            background-color: #F1F5F9;
            border-color: #94A3B8;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QTextEdit, QPlainTextEdit {
            background-color: #FFFFFF;
            color: #1E222B;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 6px 10px;
            selection-background-color: #F2B830;
            selection-color: #161920;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QTextEdit:focus {
            border: 1.5px solid #E5A93C;
        }
        QTableWidget {
            background-color: #FFFFFF;
            alternate-background-color: #F9FAFB;
            border: 1px solid #E2E6EE;
            border-radius: 8px;
            color: #1E222B;
            gridline-color: #EDF0F5;
            selection-background-color: #FEF3C7;
            selection-color: #161920;
        }
        QHeaderView::section {
            background-color: #1E222B;
            color: #F8FAFC;
            padding: 8px 10px;
            border: none;
            border-right: 1px solid #2D3342;
            font-weight: 700;
            font-size: 12px;
        }
        QTabWidget::pane {
            border: 1px solid #E2E6EE;
            border-radius: 8px;
            background-color: #FFFFFF;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #E8ECF2;
            color: #475569;
            padding: 9px 18px;
            margin-right: 4px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #1E222B;
            color: #F2B830;
        }
        QGroupBox {
            font-weight: 700;
            color: #1E222B;
            border: 1px solid #E2E6EE;
            border-radius: 8px;
            margin-top: 10px;
            padding-top: 12px;
            background-color: #FFFFFF;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
        }
        QScrollBar:vertical {
            background: #F1F5F9;
            width: 10px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: #CBD5E1;
            border-radius: 5px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: #94A3B8;
        }
    )";
}

} // namespace Theme
} // namespace i2
