#pragma once

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "../../Source_Code/datastructures/OrderQueue.h"
#include "../../Source_Code/datastructures/ProductBST.h"
#include "../../Source_Code/datastructures/SinglyLinkedList.h"
#include "../../Source_Code/models/Models.h"

namespace i2 {

/**
 * Custom QPainter Horizontal Bar Chart for Dashboard Category Stock Valuation.
 */
class CategoryBarChartWidget : public QWidget {
public:
    struct BarItem {
        QString label;
        double value;
        int units;
    };

    explicit CategoryBarChartWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(250);
    }

    void setItems(const std::vector<BarItem>& items) {
        m_items = items;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), Qt::white);

        if (m_items.empty()) {
            p.setPen(QColor("#6B7280"));
            p.drawText(rect(), Qt::AlignCenter, "No inventory data available.");
            return;
        }

        double maxVal = 1.0;
        for (const auto& it : m_items) {
            if (it.value > maxVal) maxVal = it.value;
        }

        int count = std::min<int>(static_cast<int>(m_items.size()), 8);
        int leftMargin = 185;
        int rightMargin = 115;
        int topMargin = 12;
        int bottomMargin = 12;
        int availW = std::max(60, width() - leftMargin - rightMargin);
        int availH = std::max(60, height() - topMargin - bottomMargin);
        int rowH = availH / std::max(1, count);
        int barH = std::max(14, std::min(22, rowH - 8));

        QFont labelFont("Segoe UI", 9);
        QFont valFont("Segoe UI", 9, QFont::Bold);

        for (int i = 0; i < count; ++i) {
            const auto& it = m_items[i];
            int y = topMargin + i * rowH + (rowH - barH) / 2;

            // Category label
            p.setFont(labelFont);
            p.setPen(QColor("#1E222B"));
            QString shortLbl = it.label.length() > 26 ? it.label.left(24) + ".." : it.label;
            p.drawText(QRect(8, y - 2, leftMargin - 16, barH + 4),
                       Qt::AlignVCenter | Qt::AlignRight, shortLbl);

            // Track background
            QRect trackRect(leftMargin, y, availW, barH);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#F1F5F9"));
            p.drawRoundedRect(trackRect, 5, 5);

            // Value bar (alternating Gold & Charcoal)
            int barW = static_cast<int>((it.value / maxVal) * availW);
            barW = std::max(6, barW);
            QColor barColor = (i % 2 == 0) ? QColor("#F2B830") : QColor("#252B38");
            p.setBrush(barColor);
            p.drawRoundedRect(QRect(leftMargin, y, barW, barH), 5, 5);

            // Value text
            p.setFont(valFont);
            p.setPen(QColor("#334155"));
            QString valStr = QString("PKR %1k").arg(it.value / 1000.0, 0, 'f', 1);
            p.drawText(QRect(leftMargin + availW + 8, y - 2, rightMargin - 12, barH + 4),
                       Qt::AlignVCenter | Qt::AlignLeft, valStr);
        }
    }

private:
    std::vector<BarItem> m_items;
};

/**
 * Custom QPainter Singly Linked List Node-Chain Visualizer.
 */
class LinkedListVisualizerWidget : public QWidget {
public:
    explicit LinkedListVisualizerWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(130);
    }

    void setList(const SinglyLinkedList<Product>& list, const QString& highlightId = "") {
        m_nodes.clear();
        m_highlightId = highlightId;
        list.traverse([&](const Product& prod, std::size_t) {
            m_nodes.push_back(prod);
        });
        int totalW = std::max(600, static_cast<int>(m_nodes.size()) * 175 + 140);
        setMinimumWidth(totalW);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#FAFBFD"));

        int x = 20;
        int y = 34;
        int boxW = 132;
        int boxH = 62;
        int gap = 40;

        // HEAD badge
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#1E222B"));
        p.drawRoundedRect(x, 6, 56, 20, 4, 4);
        p.setPen(QColor("#F2B830"));
        p.setFont(QFont("Segoe UI", 8, QFont::Bold));
        p.drawText(QRect(x, 6, 56, 20), Qt::AlignCenter, "HEAD");

        if (m_nodes.empty()) {
            p.setPen(QColor("#DC2626"));
            p.setFont(QFont("Segoe UI", 10, QFont::Bold));
            p.drawText(QRect(x, y, 100, boxH), Qt::AlignVCenter, "NULL (Empty)");
            return;
        }

        for (std::size_t i = 0; i < m_nodes.size(); ++i) {
            const auto& prod = m_nodes[i];
            bool isHighlighted = (!m_highlightId.isEmpty() &&
                                  QString::fromStdString(prod.id).compare(m_highlightId, Qt::CaseInsensitive) == 0);

            QRect dataRect(x, y, boxW - 26, boxH);
            QRect nextRect(x + boxW - 26, y, 26, boxH);

            p.setPen(QPen(isHighlighted ? QColor("#D97706") : QColor("#1E222B"), isHighlighted ? 2.5 : 1.5));
            p.setBrush(isHighlighted ? QColor("#FEF3C7") : Qt::white);
            p.drawRoundedRect(x, y, boxW, boxH, 6, 6);
            p.drawLine(x + boxW - 26, y, x + boxW - 26, y + boxH);

            p.setPen(QColor("#1E222B"));
            p.setFont(QFont("Segoe UI", 8, QFont::Bold));
            p.drawText(dataRect.adjusted(5, 4, -4, -36), Qt::AlignLeft | Qt::AlignVCenter,
                       QString::fromStdString(prod.id));

            p.setFont(QFont("Segoe UI", 7));
            p.setPen(QColor("#475569"));
            QString nm = QString::fromStdString(prod.name);
            if (nm.length() > 14) nm = nm.left(13) + "..";
            p.drawText(dataRect.adjusted(5, 22, -4, -18), Qt::AlignLeft | Qt::AlignVCenter, nm);

            p.setPen(QColor("#0F766E"));
            p.drawText(dataRect.adjusted(5, 40, -4, -2), Qt::AlignLeft | Qt::AlignVCenter,
                       QString("Qty: %1").arg(prod.quantity));

            p.setPen(QColor("#64748B"));
            p.setFont(QFont("Segoe UI", 7, QFont::Bold));
            p.drawText(nextRect, Qt::AlignCenter, "ptr");

            // Arrow to next node
            int ax1 = x + boxW;
            int ay = y + boxH / 2;
            int ax2 = x + boxW + gap - 4;
            p.setPen(QPen(QColor("#E5A93C"), 2));
            p.drawLine(ax1, ay, ax2, ay);
            p.drawLine(ax2 - 6, ay - 5, ax2, ay);
            p.drawLine(ax2 - 6, ay + 5, ax2, ay);

            x += boxW + gap;
        }

        // NULL terminator
        p.setPen(QPen(QColor("#94A3B8"), 1.5, Qt::DashLine));
        p.setBrush(QColor("#F1F5F9"));
        p.drawRoundedRect(x, y + 14, 56, 34, 6, 6);
        p.setPen(QColor("#DC2626"));
        p.setFont(QFont("Segoe UI", 9, QFont::Bold));
        p.drawText(QRect(x, y + 14, 56, 34), Qt::AlignCenter, "NULL");
    }

private:
    std::vector<Product> m_nodes;
    QString m_highlightId;
};

/**
 * Custom QPainter FIFO Queue Visualizer for Pending Purchase Orders.
 */
class QueueVisualizerWidget : public QWidget {
public:
    explicit QueueVisualizerWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(130);
    }

    void setQueue(const OrderQueue& queue) {
        m_orders.clear();
        auto arr = queue.toArray();
        for (std::size_t i = 0; i < arr.size(); ++i) {
            m_orders.push_back(arr[i]);
        }
        int totalW = std::max(580, static_cast<int>(m_orders.size()) * 190 + 120);
        setMinimumWidth(totalW);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#FAFBFD"));

        if (m_orders.empty()) {
            p.setPen(QColor("#6B7280"));
            p.setFont(QFont("Segoe UI", 10, QFont::Bold));
            p.drawText(rect(), Qt::AlignCenter, "Queue is EMPTY (FRONT = NULL, REAR = NULL)");
            return;
        }

        int x = 24;
        int y = 36;
        int boxW = 152;
        int boxH = 66;
        int gap = 36;

        for (std::size_t i = 0; i < m_orders.size(); ++i) {
            const auto& po = m_orders[i];
            if (i == 0) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor("#059669"));
                p.drawRoundedRect(x, 8, 92, 20, 4, 4);
                p.setPen(Qt::white);
                p.setFont(QFont("Segoe UI", 8, QFont::Bold));
                p.drawText(QRect(x, 8, 92, 20), Qt::AlignCenter, "FRONT (Dequeue)");
            }
            if (i + 1 == m_orders.size()) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor("#1E222B"));
                p.drawRoundedRect(x + boxW - 88, 108, 88, 20, 4, 4);
                p.setPen(QColor("#F2B830"));
                p.setFont(QFont("Segoe UI", 8, QFont::Bold));
                p.drawText(QRect(x + boxW - 88, 108, 88, 20), Qt::AlignCenter, "REAR (Enqueue)");
            }

            p.setPen(QPen(i == 0 ? QColor("#059669") : QColor("#1E222B"), 1.8));
            p.setBrush(i == 0 ? QColor("#ECFDF5") : Qt::white);
            p.drawRoundedRect(x, y, boxW, boxH, 7, 7);

            p.setPen(QColor("#1E222B"));
            p.setFont(QFont("Segoe UI", 9, QFont::Bold));
            p.drawText(QRect(x + 8, y + 6, boxW - 16, 18), Qt::AlignLeft, QString::fromStdString(po.orderId));

            p.setFont(QFont("Segoe UI", 8));
            p.setPen(QColor("#475569"));
            QString prod = QString::fromStdString(po.productName);
            if (prod.length() > 19) prod = prod.left(18) + "..";
            p.drawText(QRect(x + 8, y + 25, boxW - 16, 16), Qt::AlignLeft, prod);

            p.setPen(QColor("#B45309"));
            p.setFont(QFont("Segoe UI", 8, QFont::Bold));
            p.drawText(QRect(x + 8, y + 44, boxW - 16, 16), Qt::AlignLeft,
                       QString("Qty: %1 | %2").arg(po.quantity).arg(QString::fromStdString(po.productId)));

            if (i + 1 < m_orders.size()) {
                int ax1 = x + boxW;
                int ay = y + boxH / 2;
                int ax2 = x + boxW + gap - 4;
                p.setPen(QPen(QColor("#F2B830"), 2));
                p.drawLine(ax1, ay, ax2, ay);
                p.drawLine(ax2 - 6, ay - 5, ax2, ay);
                p.drawLine(ax2 - 6, ay + 5, ax2, ay);
            }
            x += boxW + gap;
        }
    }

private:
    std::vector<PurchaseOrder> m_orders;
};

/**
 * Custom QPainter Binary Search Tree Visualizer.
 */
class BSTVisualizerWidget : public QWidget {
public:
    explicit BSTVisualizerWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(300);
        setMinimumWidth(680);
    }

    void setBST(const ProductBST* bst) {
        m_bst = bst;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#FAFBFD"));

        if (!m_bst || !m_bst->root()) {
            p.setPen(QColor("#6B7280"));
            p.drawText(rect(), Qt::AlignCenter, "BST is empty.");
            return;
        }

        // Compute in-order X index and depth Y for clean non-overlapping layout
        struct NodePos {
            const BSTNode* node;
            int orderIdx;
            int depth;
        };
        std::vector<NodePos> positions;
        int maxDepth = 0;
        std::function<void(const BSTNode*, int)> collect = [&](const BSTNode* n, int d) {
            if (!n) return;
            collect(n->left, d + 1);
            positions.push_back({n, static_cast<int>(positions.size()), d});
            if (d > maxDepth) maxDepth = d;
            collect(n->right, d + 1);
        };
        collect(m_bst->root(), 0);

        int count = std::max(1, static_cast<int>(positions.size()));
        int padX = 36;
        int padY = 30;
        double stepX = static_cast<double>(std::max(300, width() - 2 * padX)) / std::max(1, count - 1);
        double stepY = static_cast<double>(std::max(120, height() - 2 * padY)) / std::max(1, maxDepth);
        if (maxDepth == 0) stepY = 0;
        if (count == 1) stepX = 0;

        auto findPos = [&](const BSTNode* target) -> QPointF {
            for (const auto& np : positions) {
                if (np.node == target) {
                    double px = (count == 1) ? width() / 2.0 : (padX + np.orderIdx * stepX);
                    double py = padY + np.depth * std::min(stepY, 65.0);
                    return QPointF(px, py);
                }
            }
            return QPointF(0, 0);
        };

        // Draw edges first
        p.setPen(QPen(QColor("#94A3B8"), 1.6));
        for (const auto& np : positions) {
            QPointF from = findPos(np.node);
            if (np.node->left) {
                p.drawLine(from, findPos(np.node->left));
            }
            if (np.node->right) {
                p.drawLine(from, findPos(np.node->right));
            }
        }

        // Draw nodes
        int radius = (count > 16) ? 18 : 22;
        for (const auto& np : positions) {
            QPointF pt = findPos(np.node);
            bool isRoot = (np.node == m_bst->root());
            p.setPen(QPen(isRoot ? QColor("#D97706") : QColor("#1E222B"), 2.0));
            p.setBrush(isRoot ? QColor("#F2B830") : QColor("#1E222B"));
            p.drawEllipse(pt, radius, radius);

            p.setPen(isRoot ? QColor("#161920") : QColor("#FFFFFF"));
            p.setFont(QFont("Segoe UI", (count > 16) ? 7 : 8, QFont::Bold));
            QString keyTxt = (m_bst->mode() == BSTKeyMode::ByPrice)
                ? QString::number(static_cast<int>(np.node->data.sellingPrice))
                : QString::number(np.node->data.quantity);
            p.drawText(QRectF(pt.x() - radius, pt.y() - radius, radius * 2, radius * 2),
                       Qt::AlignCenter, keyTxt);
        }

        // Legend
        p.setPen(QColor("#475569"));
        p.setFont(QFont("Segoe UI", 8));
        QString modeStr = (m_bst->mode() == BSTKeyMode::ByPrice)
            ? "Node Value = Selling Price (PKR) | Gold = Root"
            : "Node Value = Available Quantity (Units) | Gold = Root";
        p.drawText(QRect(12, height() - 22, width() - 24, 18), Qt::AlignLeft, modeStr);
    }

private:
    const ProductBST* m_bst = nullptr;
};

} // namespace i2
