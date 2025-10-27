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

QPointF LineObject::getTransformedStart() const { return m_startPoint; }
QPointF LineObject::getTransformedEnd()   const { return m_endPoint; }
QPointF LineObject::getLocalPoint(const QPointF& scenePoint) const { return scenePoint; }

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

    prepareGeometryChange();
    if (handleIndex == 0)
        m_startPoint = scenePos;
    else
        m_endPoint = scenePos;

    updateObject();
}

void LineObject::translate(double tx, double ty)
{
    prepareGeometryChange();
    m_startPoint.rx() += tx;
    m_endPoint.rx() += tx;
    m_startPoint.ry() += ty;
    m_endPoint.ry() += ty;
    updateObject();
}

void LineObject::rotate(double angleDegrees)
{
    double rad = angleDegrees * M_PI / 180.0;
    auto rot = [&](QPointF p){
        double x = p.x();
        double y = p.y();
        return QPointF(x * cos(rad) - y * sin(rad), x * sin(rad) + y * cos(rad));
    };
    prepareGeometryChange();
    m_startPoint = rot(m_startPoint);
    m_endPoint = rot(m_endPoint);
    updateObject();
}

void LineObject::scale(double sx, double sy)
{
    prepareGeometryChange();
    m_startPoint.setX(m_startPoint.x() * sx);
    m_startPoint.setY(m_startPoint.y() * sy);
    m_endPoint.setX(m_endPoint.x() * sx);
    m_endPoint.setY(m_endPoint.y() * sy);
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

QString LineObject::formatCoeff(double value, const QString& var, bool isFirst) const
{
    if (qFuzzyIsNull(value)) {
        return var.isEmpty() ? "+ 0" : (isFirst ? "0" + var : "+ 0" + var);
    }

    QString sign;
    if (value > 0) {
        sign = isFirst ? "" : "+ ";
    } else {
        sign = "- ";
        value = -value;
    }

    return QString("%1%2%3").arg(sign).arg(value).arg(var);
}

QString LineObject::equationToString() const
{
    LineEquation eq = getEquation();

    QString result;

    // A — первый коэффициент
    result += formatCoeff(eq.A, "x", true) + " ";
    // B
    result += formatCoeff(eq.B, "y", false) + " ";
    // C
    result += formatCoeff(eq.C, "", false) + " ";

    result += "= 0";

    return result.simplified();
}

void LineObject::setEquation(const LineEquation& eq)
{
    double A = eq.A;
    double B = eq.B;
    double C = eq.C;

    QPointF p1, p2;

    if (fabs(B) > 1e-6) {
        double y1 = (-C) / B;
        double y2 = (-(A * 100 + C)) / B;
        p1 = QPointF(0, y1);
        p2 = QPointF(100, y2);
    } else if (fabs(A) > 1e-6) {
        double x = -C / A;
        p1 = QPointF(x, 0);
        p2 = QPointF(x, 100);
    } else {
        return;
    }

    // 🔥 исправь под твои реальные имена
    m_startPoint = p1;
    m_endPoint   = p2;

    prepareGeometryChange();
    update();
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
