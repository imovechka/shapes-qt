#pragma once
#include "ShapeItem.h"
#include <QPainter>
#include <QStyledItemDelegate>

// Рисует в ячейке значки вместо числа фигур данного типа:
// 1-3 -> один значок, 4-10 -> два, больше 10 -> три
class CountDelegate : public QStyledItemDelegate {
public:
    CountDelegate(int typeColumn, QObject* parent)
        : QStyledItemDelegate(parent), typeColumn_(typeColumn) {}

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        }
        int count = index.data().toInt();
        if (count <= 0) return;
        int icons = count <= 3 ? 1 : (count <= 10 ? 2 : 3);
        QString type = index.sibling(index.row(), typeColumn_).data().toString();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(QColor(180, 210, 250));
        painter->setPen(Qt::black);
        for (int i = 0; i < icons; i++) {
            QPainterPath path = shapePath(type, 18, 16, 5);
            path.translate(option.rect.left() + 16 + i * 24, option.rect.center().y());
            painter->drawPath(path);
        }
        painter->restore();
    }

private:
    int typeColumn_;
};
