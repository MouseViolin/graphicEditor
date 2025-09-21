#include "LineObject.h"
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QDebug>
#include <cmath>

LineObject::LineObject(const QPointF& startPoint, const QPointF& endPoint, QGraphicsItem* parent)
    : GraphicObject(parent)
    , m_startPoint(startPoint)
    , m_endPoint(endPoint)
{
    // Настройка стилей для линии
    setDefaultPen(QPen(Qt::black, 2, Qt::SolidLine));
    setHighlightPen(QPen(Qt::blue, 2, Qt::DashLine));
}

void LineObject::setPoints(const QPointF& startPoint, const QPointF& endPoint)
{
    prepareGeometryChange();
    m_startPoint = startPoint;
    m_endPoint = endPoint;
    updateObject();
}

QPointF LineObject::getTransformedStart() const
{
    return getTransformedPoint(m_startPoint);
}

QPointF LineObject::getTransformedEnd() const
{
    return getTransformedPoint(m_endPoint);
}

QRectF LineObject::boundingRect() const
{
    QPointF start = getTransformedStart();
    QPointF end = getTransformedEnd();
    
    QRectF rect = QRectF(start, end).normalized();
    rect = rect.adjusted(-HANDLE_SIZE, -HANDLE_SIZE, HANDLE_SIZE, HANDLE_SIZE);
    
    return rect;
}

QPainterPath LineObject::shape() const
{
    QPainterPath path;
    QPointF start = getTransformedStart();
    QPointF end = getTransformedEnd();
    
    path.moveTo(start);
    path.lineTo(end);
    
    // Создаем "толстую" линию для лучшего попадания
    QPainterPathStroker stroker;
    stroker.setWidth(50);
    return stroker.createStroke(path);
}

void LineObject::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    
    QPointF start = getTransformedStart();
    QPointF end = getTransformedEnd();
    
    // Рисуем линию
    painter->setPen(getCurrentPen());
    painter->drawLine(start, end);
    
    // Рисуем ручки редактирования если объект выделен
    if (isHighlighted()) {
        drawHandles(painter);
    }
}

QList<QPointF> LineObject::getEditHandles() const
{
    QList<QPointF> handles;
    handles.append(getTransformedStart());
    handles.append(getTransformedEnd());
    return handles;
}

int LineObject::getHandleAt(const QPointF& scenePos) const
{
    for (int i = 0; i < 2; ++i) {
        QPointF handlePos = getHandlePosition(i);
        double distance = QLineF(scenePos, handlePos).length();
        if (distance <= HANDLE_HIT_RADIUS) {
            return i;
        }
    }
    return -1;
}

void LineObject::moveHandle(int handleIndex, const QPointF& scenePos)
{
    if (handleIndex < 0 || handleIndex > 1) return;
    
    // Преобразуем координаты сцены в локальные координаты объекта
    QPointF localPos = getLocalPoint(scenePos);
    
    prepareGeometryChange();
    if (handleIndex == 0) {
        m_startPoint = localPos;
    } else {
        m_endPoint = localPos;
    }
    updateObject();
}

QString LineObject::getObjectInfo() const
{
    QPointF start = getTransformedStart();
    QPointF end = getTransformedEnd();
    
    return QString("Line: (%1, %2) - (%3, %4)")
           .arg(start.x(), 0, 'f', 1)
           .arg(start.y(), 0, 'f', 1)
           .arg(end.x(), 0, 'f', 1)
           .arg(end.y(), 0, 'f', 1);
}

LineObject::LineEquation LineObject::getEquation() const
{
    QPointF start = getTransformedStart();
    QPointF end = getTransformedEnd();
    
    LineEquation eq;
    eq.A = end.y() - start.y();
    eq.B = start.x() - end.x();
    eq.C = end.x() * start.y() - start.x() * end.y();
    
    return eq;
}

void LineObject::drawHandles(QPainter* painter) const
{
    painter->save();
    
    // Настройка стиля ручек
    painter->setBrush(Qt::red);
    painter->setPen(QPen(Qt::white, 2));
    
    // Рисуем ручки
    for (int i = 0; i < 2; ++i) {
        QPointF handlePos = getHandlePosition(i);
        QRectF handleRect(handlePos.x() - HANDLE_SIZE/2, 
                         handlePos.y() - HANDLE_SIZE/2, 
                         HANDLE_SIZE, HANDLE_SIZE);
        painter->drawEllipse(handleRect);
    }
    
    painter->restore();
}

QPointF LineObject::getHandlePosition(int handleIndex) const
{
    if (handleIndex == 0) {
        return getTransformedStart();
    } else {
        return getTransformedEnd();
    }
}
