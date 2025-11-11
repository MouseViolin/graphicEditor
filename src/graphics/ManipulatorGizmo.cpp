#include "ManipulatorGizmo.h"
#include "GraphicObject.h"
#include <QDebug>
#include <cmath>

ManipulatorGizmo::ManipulatorGizmo(QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_targetObject(nullptr)
    , m_size(DEFAULT_SIZE)
    , m_activeAxis(-1)
{
    // Инициализация цветов осей
    m_axisColors[0] = QColor(255, 0, 0);   // X - красный
    m_axisColors[1] = QColor(0, 255, 0);   // Y - зеленый
    m_axisColors[2] = QColor(0, 100, 255); // Z - синий (оттенок синего для видимости)
    
    // Все оси видимы по умолчанию
    m_axisVisible[0] = true;
    m_axisVisible[1] = true;
    m_axisVisible[2] = true;
    
    // Настройка флагов
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemIsMovable, false);
    setAcceptedMouseButtons(Qt::NoButton);
}

void ManipulatorGizmo::setTargetObject(GraphicObject* obj)
{
    m_targetObject = obj;
    updatePosition();
}

int ManipulatorGizmo::getAxisAt(const QPointF& scenePos) const
{
    QPointF localPos = scenePos - m_position;
    
    // Проверяем каждую ось
    for (int i = 0; i < 3; ++i) {
        if (!m_axisVisible[i]) continue;
        
        double distance = getDistanceToAxis(localPos, i);
        if (distance <= HIT_RADIUS) {
            return i;
        }
    }
    
    return -1;
}

QVector3D ManipulatorGizmo::getAxisDirection(int axis) const
{
    if (axis < 0 || axis >= 3) return QVector3D(0, 0, 0);
    
    // Направления соответствуют визуальной ориентации осей в 2D
    switch (axis) {
        case 0: return QVector3D(1, 0, 0);         // X - вправо
        case 1: return QVector3D(0, 1, 0);         // Y - вниз
        case 2: return QVector3D(-0.707, -0.707, 1); // Z - глубина + изометрия
        default: return QVector3D(0, 0, 0);
    }
}

QRectF ManipulatorGizmo::boundingRect() const
{
    return QRectF(-m_size, -m_size, 2 * m_size, 2 * m_size);
}

void ManipulatorGizmo::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    
    painter->save();
    
    // Рисуем каждую ось
    for (int i = 0; i < 3; ++i) {
        if (!m_axisVisible[i]) continue;
        
        QColor color = m_axisColors[i];
        if (i == m_activeAxis) {
            color = color.lighter(120); // Делаем ярче активную ось
        }
        
        drawAxis(painter, i, color);
    }
    
    // Рисуем центр (круг)
    painter->setBrush(Qt::white);
    painter->setPen(QPen(Qt::black, 2));
    painter->drawEllipse(QPointF(0, 0), 5, 5);
    
    painter->restore();
}

void ManipulatorGizmo::updatePosition()
{
    if (m_targetObject) {
        // Для линии используем центр между двумя точками
        QPointF center = m_targetObject->getTransformedPoint(QPointF(0, 0));
        
        // Попробуем получить реальный центр объекта через boundingRect
        QRectF bounds = m_targetObject->boundingRect();
        QPointF boundsCenter = bounds.center();
        QPointF sceneCenter = m_targetObject->mapToScene(boundsCenter);
        
        setPosition(sceneCenter);
    }
}

void ManipulatorGizmo::setPosition(const QPointF& position)
{
    prepareGeometryChange();
    m_position = position;
    setPos(position);
}

void ManipulatorGizmo::setTargetPosition(const QPointF& position)
{
    prepareGeometryChange();
    m_position = position;
    setPos(position);
}

void ManipulatorGizmo::setAxisVisible(int axis, bool visible)
{
    if (axis >= 0 && axis < 3) {
        m_axisVisible[axis] = visible;
        update();
    }
}

bool ManipulatorGizmo::isAxisVisible(int axis) const
{
    if (axis >= 0 && axis < 3) {
        return m_axisVisible[axis];
    }
    return false;
}

void ManipulatorGizmo::setAxisColor(int axis, const QColor& color)
{
    if (axis >= 0 && axis < 3) {
        m_axisColors[axis] = color;
        update();
    }
}

QColor ManipulatorGizmo::getAxisColor(int axis) const
{
    if (axis >= 0 && axis < 3) {
        return m_axisColors[axis];
    }
    return QColor();
}

void ManipulatorGizmo::setActiveAxis(int axis)
{
    if (m_activeAxis != axis) {
        m_activeAxis = axis;
        update();
    }
}

void ManipulatorGizmo::drawAxis(QPainter* painter, int axis, const QColor& color)
{
    painter->save();
    
    // Рисуем линию оси
    painter->setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap));
    QPointF endPoint = getAxisEndPoint(axis);
    painter->drawLine(QPointF(0, 0), endPoint);
    
    // Рисуем стрелку (треугольник)
    QPointF tip = endPoint;
    QPointF base = tip * 0.8; // Основание стрелки на 80% от конца
    
    // Вычисляем перпендикуляр для стрелки
    QPointF dir = endPoint;
    double length = std::sqrt(dir.x() * dir.x() + dir.y() * dir.y());
    if (length > 0) {
        dir = dir / length;
    }
    
    // Перпендикулярный вектор
    QPointF perp(-dir.y(), dir.x());
    
    // Треугольник для стрелки
    QPolygonF arrow;
    arrow << tip;
    arrow << (base + perp * ARROW_WIDTH / 2.0);
    arrow << (base - perp * ARROW_WIDTH / 2.0);
    
    painter->setBrush(color);
    painter->setPen(QPen(color, 2));
    painter->drawPolygon(arrow);
    
    painter->restore();
}

QPointF ManipulatorGizmo::getAxisEndPoint(int axis) const
{
    double length = m_size * ARROW_LENGTH / DEFAULT_SIZE;
    
    // Изометрическая проекция для удобного зрительного понимания
    switch (axis) {
        case 0: // X - вправо
            return QPointF(length, 0);
        case 1: // Y - вниз (для инвертированных координат сцены)
            return QPointF(0, length);
        case 2: // Z - глубина (изометрическая диагональ влево-вверх)
            return QPointF(-length * 0.707, -length * 0.707); // cos(45°) * sqrt(2)
        default: return QPointF(0, 0);
    }
}

QPainterPath ManipulatorGizmo::getAxisPath(int axis) const
{
    QPainterPath path;
    QPointF endPoint = getAxisEndPoint(axis);
    path.moveTo(QPointF(0, 0));
    path.lineTo(endPoint);
    return path;
}

double ManipulatorGizmo::getDistanceToAxis(const QPointF& point, int axis) const
{
    QPointF endPoint = getAxisEndPoint(axis);
    
    // Проекция точки на линию оси
    double t = (point.x() * endPoint.x() + point.y() * endPoint.y()) / 
               (endPoint.x() * endPoint.x() + endPoint.y() * endPoint.y());
    
    // Ограничиваем t отрезком [0, 1]
    t = qMax(0.0, qMin(1.0, t));
    
    QPointF projected = QPointF(endPoint.x() * t, endPoint.y() * t);
    QPointF diff = point - projected;
    
    return std::sqrt(diff.x() * diff.x() + diff.y() * diff.y());
}

bool ManipulatorGizmo::containsPoint(const QPointF& scenePos) const
{
    // Проверяем попадание в центр (круг радиусом 10)
    QPointF localPos = scenePos - m_position;
    double centerDist = std::sqrt(localPos.x() * localPos.x() + localPos.y() * localPos.y());
    if (centerDist < 10.0) {
        return true;
    }
    
    // Проверяем попадание в любую ось
    for (int i = 0; i < 3; ++i) {
        if (!m_axisVisible[i]) continue;
        double distance = getDistanceToAxis(localPos, i);
        if (distance <= HIT_RADIUS) {
            return true;
        }
    }
    
    return false;
}

QRectF ManipulatorGizmo::getExpandedBounds() const
{
    // Возвращаем расширенную область вокруг манипулятора
    // чтобы предотвратить клики на объект под ним
    const double padding = m_size * 1.2; // Увеличиваем область на 20%
    return QRectF(m_position.x() - padding, m_position.y() - padding,
                  2 * padding, 2 * padding);
}

