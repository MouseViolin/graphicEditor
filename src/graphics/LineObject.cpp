#include "LineObject.h"
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QDebug>
#include <cmath>
#include "../ui/CustomGraphicsScene.h"

LineObject::LineObject(const QPointF& startPoint, const QPointF& endPoint, QGraphicsItem* parent)
    : GraphicObject(parent)
    , m_startPoint(Point3D(startPoint))
    , m_endPoint(Point3D(endPoint))
{
    // Настройка стилей для линии
    setDefaultPen(QPen(Qt::black, 2, Qt::SolidLine));
    setHighlightPen(QPen(Qt::blue, 2, Qt::DashLine));
}

void LineObject::setPoints(const QPointF& startPoint, const QPointF& endPoint)
{
    prepareGeometryChange();
    m_startPoint = Point3D(startPoint);
    m_endPoint = Point3D(endPoint);
    updateObject();
}

void LineObject::setPoints3D(const Point3D& startPoint, const Point3D& endPoint)
{
    prepareGeometryChange();
    m_startPoint = startPoint;
    m_endPoint = endPoint;
    updateObject();
}

QPointF LineObject::getTransformedStart() const {
    QVector3D p3(m_startPoint.x(), m_startPoint.y(), m_startPoint.z());
    if (auto* s = scene()) {
        if (auto* cs = dynamic_cast<CustomGraphicsScene*>(s)) {
            return cs->project(p3);
        }
    }
    return QPointF(p3.x(), p3.y());
}

QPointF LineObject::getTransformedEnd() const {
    QVector3D p3(m_endPoint.x(), m_endPoint.y(), m_endPoint.z());
    if (auto* s = scene()) {
        if (auto* cs = dynamic_cast<CustomGraphicsScene*>(s)) {
            return cs->project(p3);
        }
    }
    return QPointF(p3.x(), p3.y());
}

QPointF LineObject::getLocalPoint(const QPointF& scenePoint) const { return scenePoint; }

QPointF LineObject::getStartPointWithZ() const
{
    return getTransformedStart();
}

QPointF LineObject::getEndPointWithZ() const
{
    return getTransformedEnd();
}

QRectF LineObject::boundingRect() const
{
    QPointF start = getStartPointWithZ();
    QPointF end = getEndPointWithZ();
    
    QRectF rect = QRectF(start, end).normalized();
    rect = rect.adjusted(-HANDLE_SIZE, -HANDLE_SIZE, HANDLE_SIZE, HANDLE_SIZE);
    
    return rect;
}

QPainterPath LineObject::shape() const
{
    QPainterPath path;
    QPointF start = getStartPointWithZ();
    QPointF end = getEndPointWithZ();
    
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
    
    QPointF start = getStartPointWithZ();
    QPointF end = getEndPointWithZ();
    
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
    handles.append(getStartPointWithZ());
    handles.append(getEndPointWithZ());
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
        m_startPoint = Point3D(scenePos);
    else
        m_endPoint = Point3D(scenePos);

    updateObject();
}

void LineObject::translate(double tx, double ty)
{
    prepareGeometryChange();
    m_startPoint = Point3D(m_startPoint.x() + tx, m_startPoint.y() + ty, m_startPoint.z());
    m_endPoint   = Point3D(m_endPoint.x()   + tx, m_endPoint.y()   + ty, m_endPoint.z());
    updateObject();
}

void LineObject::rotate(double angleDegrees)
{
    // Поворот вокруг оси Z относительно начала координат
    TransformMatrix r = TransformMatrix::rotationZ(angleDegrees);
    auto apply = [&](Point3D p){
        QVector3D v(r.transform(QVector3D(p.x(), p.y(), p.z())));
        return Point3D(v.x(), v.y(), v.z());
    };
    prepareGeometryChange();
    m_startPoint = apply(m_startPoint);
    m_endPoint   = apply(m_endPoint);
    updateObject();
}

void LineObject::scale(double sx, double sy)
{
    TransformMatrix s = TransformMatrix::scaling(sx, sy, 1.0);
    auto apply = [&](Point3D p){
        QVector3D v(s.transform(QVector3D(p.x(), p.y(), p.z())));
        return Point3D(v.x(), v.y(), v.z());
    };
    prepareGeometryChange();
    m_startPoint = apply(m_startPoint);
    m_endPoint   = apply(m_endPoint);
    updateObject();
}

QString LineObject::getObjectInfo() const
{
    const Point3D& start = m_startPoint;
    const Point3D& end   = m_endPoint;

    return QString("Line: (%1, %2, %3) - (%4, %5, %6)")
           .arg(start.x(), 0, 'f', 1)
           .arg(start.y(), 0, 'f', 1)
           .arg(start.z(), 0, 'f', 1)
           .arg(end.x(), 0, 'f', 1)
           .arg(end.y(), 0, 'f', 1)
           .arg(end.z(), 0, 'f', 1);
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
        return getStartPointWithZ();
    } else {
        return getEndPointWithZ();
    }
}

QPointF LineObject::getStartScenePos() const
{
    return getStartPointWithZ();
}

QPointF LineObject::getEndScenePos() const
{
    return getEndPointWithZ();
}
QString LineObject::equationToString3D() const {
    Point3D s = getStartPoint3D();
    Point3D e = getEndPoint3D();
    double dx = e.x() - s.x();
    double dy = e.y() - s.y();
    double dz = e.z() - s.z();
    return QString("(x, y, z) = (%1, %2, %3) + t*(%4, %5, %6)")
        .arg(s.x()).arg(s.y()).arg(s.z())
        .arg(dx).arg(dy).arg(dz);
}