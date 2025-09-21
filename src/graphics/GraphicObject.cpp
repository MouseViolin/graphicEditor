#include "GraphicObject.h"
#include <QDebug>

GraphicObject::GraphicObject(QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , m_isHighlighted(false)
    , m_isGrouped(false)
{
    // Настройка флагов объекта
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemIsMovable, false);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
    
    // Настройка стилей по умолчанию
    m_defaultPen = QPen(Qt::black, 2, Qt::SolidLine);
    m_highlightPen = QPen(Qt::blue, 2, Qt::DashLine);
}

void GraphicObject::setTransform(const TransformMatrix& transform)
{
    m_transform = transform;
    updateObject();
}

void GraphicObject::translate(double tx, double ty)
{
    m_transform.translate(tx, ty);
    updateObject();
}

void GraphicObject::rotate(double angleDegrees)
{
    m_transform.rotate(angleDegrees);
    updateObject();
}

void GraphicObject::scale(double sx, double sy)
{
    m_transform.scale(sx, sy);
    updateObject();
}

QPointF GraphicObject::getTransformedPoint(const QPointF& localPoint) const
{
    return m_transform.transform(localPoint);
}

QPointF GraphicObject::getLocalPoint(const QPointF& scenePoint) const
{
    return m_transform.inverseTransform(scenePoint);
}

void GraphicObject::setHighlighted(bool highlighted)
{
    if (m_isHighlighted != highlighted) {
        m_isHighlighted = highlighted;
        updateObject();
    }
}

void GraphicObject::updateObject()
{
    update(); // Перерисовываем объект
    // Уведомляем сцену об изменении через prepareGeometryChange
    prepareGeometryChange();
}
