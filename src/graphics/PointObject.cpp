#include "PointObject.h"
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QDebug>
#include <cmath>
#include "../ui/CustomGraphicsScene.h"

PointObject::PointObject(const QPointF& position, QGraphicsItem* parent)
    : GraphicObject(parent)
    , m_position(position)
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemIsMovable, false); // Управляем движением через манипуляторы
    
    // Настройка стилей
    setDefaultPen(QPen(Qt::black, 2));
    setHighlightPen(QPen(Qt::red, 3));
}

PointObject::PointObject(const Point3D& position, QGraphicsItem* parent)
    : GraphicObject(parent)
    , m_position(position)
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemIsMovable, false);
    
    // Настройка стилей
    setDefaultPen(QPen(Qt::black, 2));
    setHighlightPen(QPen(Qt::red, 3));
}

void PointObject::setPosition(const QPointF& position)
{
    m_position = Point3D(position);
    update();
    emit modified();
}

void PointObject::setPosition3D(const Point3D& position)
{
    m_position = position;
    update();
    emit modified();
}

QPointF PointObject::getTransformedPosition() const
{
    if (auto* s = scene()) {
        if (auto* cs = dynamic_cast<CustomGraphicsScene*>(s)) {
            return cs->project(QVector3D(m_position.x(), m_position.y(), m_position.z()));
        }
    }
    return m_position.toPointF();
}

QPointF PointObject::getPositionWithZ() const
{
    return getTransformedPosition();
}

QRectF PointObject::boundingRect() const
{
    double halfSize = POINT_SIZE / 2.0;
    QPointF posWithZ = getPositionWithZ();
    return QRectF(posWithZ.x() - halfSize, posWithZ.y() - halfSize, POINT_SIZE, POINT_SIZE);
}

QPainterPath PointObject::shape() const
{
    QPainterPath path;
    // Увеличиваем область попадания для лучшего выделения
    QRectF hitRect = boundingRect();
    hitRect.adjust(-10, -10, 10, 10); // Увеличиваем на 10 пикселей во все стороны
    path.addEllipse(hitRect);
    return path;
}

void PointObject::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    
    painter->setPen(getCurrentPen());
    painter->setBrush(QBrush(Qt::white));
    
    // Рисуем точку как круг в позиции с учетом Z-координаты
    QPointF posWithZ = getPositionWithZ();
    QRectF rect = boundingRect();
    rect.moveCenter(posWithZ);
    painter->drawEllipse(rect);
    
    // Рисуем ручки редактирования если объект выделен
    if (isHighlighted()) {
        drawHandles(painter);
    }
}

QList<QPointF> PointObject::getEditHandles() const
{
    QList<QPointF> handles;
    handles.append(getPositionWithZ()); // Центр точки с учетом Z
    return handles;
}

int PointObject::getHandleAt(const QPointF& scenePos) const
{
    QPointF localPos = mapFromScene(scenePos);
    QPointF center = getPositionWithZ();
    
    double distance = QLineF(localPos, center).length();
    if (distance <= HANDLE_HIT_RADIUS) {
        return 0; // Центр точки
    }
    
    return -1;
}

void PointObject::moveHandle(int handleIndex, const QPointF& scenePos)
{
    Q_UNUSED(handleIndex);
    
    // Преобразуем координаты сцены в локальные
    QPointF localPos = mapFromScene(scenePos);
    setPosition(localPos);
}

QString PointObject::getObjectInfo() const
{
    return QString("Point (%1, %2, %3)")
           .arg(m_position.x(), 0, 'f', 2)
           .arg(m_position.y(), 0, 'f', 2)
           .arg(m_position.z(), 0, 'f', 2);
}

void PointObject::translate(double tx, double ty)
{
    m_position = Point3D(m_position.x() + tx, m_position.y() + ty, m_position.z());
    update();
    emit modified();
}

void PointObject::rotate(double angleDegrees)
{
    Q_UNUSED(angleDegrees);
    // Точка не поворачивается
}

void PointObject::scale(double sx, double sy)
{
    Q_UNUSED(sx);
    Q_UNUSED(sy);
    // Точка не масштабируется
}

void PointObject::drawHandles(QPainter* painter) const
{
    painter->setPen(QPen(Qt::blue, 2));
    painter->setBrush(QBrush(Qt::white));
    
    // Рисуем ручку в центре точки с учетом Z-координаты
    QPointF posWithZ = getPositionWithZ();
    QRectF handleRect(posWithZ.x() - HANDLE_SIZE/2, posWithZ.y() - HANDLE_SIZE/2, HANDLE_SIZE, HANDLE_SIZE);
    painter->drawRect(handleRect);
}
