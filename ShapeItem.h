#pragma once
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QVariant>
#include <QList>
#include <QPainterPath>
#include <QPen>
#include <QtMath>

// Контур фигуры по типу; используется и на сцене, и в таблице
inline QPainterPath shapePath(const QString& type, qreal w, qreal h, int sides) {
    QPainterPath path;
    QRectF r(-w / 2, -h / 2, w, h);
    if (type == "Эллипс") {
        path.addEllipse(r);
    } else if (type == "Прямоугольник") {
        path.addRect(r);
    } else {
        QPolygonF polygon;
        for (int i = 0; i < sides; i++) {
            qreal angle = 2 * M_PI * i / sides - M_PI / 2;
            polygon << QPointF(w / 2 * qCos(angle), h / 2 * qSin(angle));
        }
        path.addPolygon(polygon);
        path.closeSubpath();
    }
    return path;
}

class ShapeItem;

// Линия связи между двумя фигурами
class Link : public QGraphicsLineItem {
public:
    Link(ShapeItem* a, ShapeItem* b);
    void updatePosition();
    ShapeItem* first;
    ShapeItem* second;
};

class ShapeItem : public QGraphicsPathItem {
public:
    ShapeItem(int id, const QString& type, qreal w, qreal h, int sides)
        : id(id), type(type) {
        setPath(shapePath(type, w, h, sides));
        setBrush(QColor(180, 210, 250));
        setPen(QPen(Qt::black, 1));
        setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);

        QGraphicsSimpleTextItem* label =
            new QGraphicsSimpleTextItem(QString::number(id), this);
        label->setPos(-label->boundingRect().width() / 2,
                      -label->boundingRect().height() / 2);
    }

    int id;
    QString type;
    QList<Link*> links;

protected:
    // при перемещении фигуры линии двигаются вместе с ней
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override {
        if (change == ItemPositionHasChanged) {
            for (Link* link : links) link->updatePosition();
        }
        return QGraphicsPathItem::itemChange(change, value);
    }
};

inline Link::Link(ShapeItem* a, ShapeItem* b) : first(a), second(b) {
    setZValue(-1);   // линии рисуются под фигурами
    setPen(QPen(Qt::darkGray, 2));
    updatePosition();
}

inline void Link::updatePosition() {
    setLine(QLineF(first->pos(), second->pos()));
}
