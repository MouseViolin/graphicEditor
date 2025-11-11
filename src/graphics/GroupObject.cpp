#include "GroupObject.h"
#include <QPainter>
#include <QGraphicsScene>
#include <QDebug>

GroupObject::GroupObject(const QList<GraphicObject*>& objects, QGraphicsItem* parent)
    : GraphicObject(parent), m_objects(objects)
{
    for (auto obj : m_objects)
        obj->setGrouped(true);
    calculateBounds();
}

GroupObject::~GroupObject()
{
    for (auto obj : m_objects)
        obj->setGrouped(false);
}



void GroupObject::addObject(GraphicObject* obj)
{
    if (!m_objects.contains(obj)) {
        m_objects.append(obj);
        obj->setGrouped(true);
        calculateBounds();
    }
}

void GroupObject::removeObject(GraphicObject* obj)
{
    if (m_objects.removeOne(obj)) {
        obj->setGrouped(false);
        calculateBounds();
    }
}

QList<GraphicObject*> GroupObject::ungroup()
{
    QList<GraphicObject*> children = m_objects; // copy
    for (auto obj : children) {
        obj->setGrouped(false);
        if (scene())
            scene()->addItem(obj);
    }
    if (scene())
        scene()->removeItem(this);
    m_objects.clear();
    return children;
}

QRectF GroupObject::boundingRect() const
{
    return m_groupBounds;
}

QPainterPath GroupObject::shape() const
{
    QPainterPath path;
    path.addRect(m_groupBounds);
    return path;
}

void GroupObject::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)
    if (isHighlighted()) {
        painter->setPen(Qt::DashLine);
        painter->drawRect(m_groupBounds);
        drawHandles(painter);
    }
}

void GroupObject::drawHandles(QPainter* painter) const
{
    painter->setBrush(Qt::blue);
    for (int i = 0; i < 8; ++i) {
        QRectF handle(getHandlePosition(i).x() - HANDLE_SIZE/2,
                      getHandlePosition(i).y() - HANDLE_SIZE/2,
                      HANDLE_SIZE, HANDLE_SIZE);
        painter->drawRect(handle);
    }
}

QPointF GroupObject::getHandlePosition(int handleIndex) const
{
    double x = m_groupBounds.left();
    double y = m_groupBounds.top();
    switch (handleIndex) {
        case 0: return QPointF(x, y);
        case 1: return QPointF(m_groupBounds.center().x(), y);
        case 2: return QPointF(m_groupBounds.right(), y);
        case 3: return QPointF(m_groupBounds.right(), m_groupBounds.center().y());
        case 4: return QPointF(m_groupBounds.right(), m_groupBounds.bottom());
        case 5: return QPointF(m_groupBounds.center().x(), m_groupBounds.bottom());
        case 6: return QPointF(x, m_groupBounds.bottom());
        case 7: return QPointF(x, m_groupBounds.center().y());
        default: return QPointF();
    }
}

QList<QPointF> GroupObject::getEditHandles() const
{
    QList<QPointF> handles;
    for (int i = 0; i < 8; ++i)
        handles.append(getHandlePosition(i));
    return handles;
}

int GroupObject::getHandleAt(const QPointF& scenePos) const
{
    for (int i = 0; i < 8; ++i) {
        if (QLineF(scenePos, getHandlePosition(i)).length() <= HANDLE_HIT_RADIUS)
            return i;
    }
    return -1;
}

void GroupObject::moveHandle(int handleIndex, const QPointF& scenePos)
{
    if (handleIndex < 0 || handleIndex > 7) return;
    // Simple resize by moving the corresponding corner/edge to scenePos
    QRectF old = m_groupBounds;
    QRectF newBounds = old;
    switch (handleIndex) {
        case 0: newBounds.setTopLeft(scenePos); break;
        case 1: newBounds.setTop(scenePos.y()); break;
        case 2: newBounds.setTopRight(scenePos); break;
        case 3: newBounds.setRight(scenePos.x()); break;
        case 4: newBounds.setBottomRight(scenePos); break;
        case 5: newBounds.setBottom(scenePos.y()); break;
        case 6: newBounds.setBottomLeft(scenePos); break;
        case 7: newBounds.setLeft(scenePos.x()); break;
    }
    // Compute scale factors relative to old bounds
    double sx = old.width()  != 0 ? newBounds.width()  / old.width()  : 1.0;
    double sy = old.height() != 0 ? newBounds.height() / old.height() : 1.0;
    QPointF origin = old.topLeft();
    for (auto obj : m_objects) {
        // scale each object's geometry around group origin
        obj->translate(-origin.x(), -origin.y());
        obj->scale(sx, sy);
        obj->translate(origin.x(), origin.y());
    }
    m_groupBounds = newBounds.normalized();
}

void GroupObject::translate(double tx, double ty)
{
    // Двигаем все дочерние объекты линейно и обновляем границы
    for (auto obj : m_objects) {
        obj->translate(tx, ty);
    }
    calculateBounds();
    update();
}

void GroupObject::rotate(double angleDegrees)
{
    for (auto obj : m_objects) {
        obj->rotate(angleDegrees);
    }
    calculateBounds();
}

void GroupObject::scale(double sx, double sy)
{
    // Масштабируем вокруг центра текущих границ группы
    QPointF center = m_groupBounds.center();
    for (auto obj : m_objects) {
        obj->translate(-center.x(), -center.y());
        obj->scale(sx, sy);
        obj->translate(center.x(), center.y());
    }
    calculateBounds();
    update();
}

void GroupObject::calculateBounds()
{
    if (m_objects.isEmpty()) {
        prepareGeometryChange();
        m_groupBounds = QRectF();
        return;
    }

    QRectF bounds = m_objects.first()->mapToScene(m_objects.first()->boundingRect()).boundingRect();
    for (int i = 1; i < m_objects.size(); ++i) {
        bounds = bounds.united(m_objects[i]->mapToScene(m_objects[i]->boundingRect()).boundingRect());
    }
    prepareGeometryChange();
    m_groupBounds = bounds;
}

QString GroupObject::getObjectInfo() const
{
    return QString("Group with %1 objects").arg(m_objects.size());
}

void GroupObject::recalculateBounds()
{
    calculateBounds();
    update();
}