#ifndef LINEOBJECT_H
#define LINEOBJECT_H

#include "GraphicObject.h"
#include <QPointF>
#include <QLineF>
#include "Point3D.h"

/**
 * @brief Класс для представления прямой линии
 * 
 * Поддерживает:
 * - Создание линии по двум точкам
 * - Редактирование концов линии
 * - Матричные трансформации
 * - Выделение и подсветку
 */
class LineObject : public GraphicObject
{
    Q_OBJECT


public:
    explicit LineObject(const QPointF& startPoint, const QPointF& endPoint, QGraphicsItem* parent = nullptr);
    virtual ~LineObject() = default;

    // Основные методы
    void setPoints(const QPointF& startPoint, const QPointF& endPoint);
    void setPoints3D(const Point3D& startPoint, const Point3D& endPoint);
    QPointF getStartPoint() const { return getStartPointWithZ(); }
    QPointF getEndPoint() const { return getEndPointWithZ(); }
    
    // 3D методы
    Point3D getStartPoint3D() const { return m_startPoint; }
    Point3D getEndPoint3D() const { return m_endPoint; }
    
    // Получение трансформированных координат
    QPointF getTransformedStart() const;
    QPointF getTransformedEnd() const;
    QPointF getLocalPoint(const QPointF& scenePoint) const;
    
    // Получение 3D координат с учетом Z-проекции
    QPointF getStartPointWithZ() const;
    QPointF getEndPointWithZ() const;
    // Геометрические методы
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
    
    // Методы для редактирования
    bool canEdit() const override { return true; }
    QList<QPointF> getEditHandles() const override;
    int getHandleAt(const QPointF& scenePos) const override;
    void moveHandle(int handleIndex, const QPointF& scenePos) override;
    
    // Информация об объекте
    QString getObjectName() const override { return "Line"; }
    QString getObjectInfo() const override;
    
    // Уравнение прямой Ax + By + C = 0
    struct LineEquation {
        double A, B, C;
    };
    LineEquation getEquation() const;
    void setEquation(const LineEquation& eq);
    QString equationToString() const;
    QString formatCoeff(double value, const QString& var, bool isFirst) const;
    // Геттеры
    QPointF getStart() const { return m_startPoint.toPointF(); }
    QPointF getEnd() const { return m_endPoint.toPointF(); }
    
    // Получение центров для манипуляторов (для концов линии)
    QPointF getStartScenePos() const;
    QPointF getEndScenePos() const;
    QString equationToString3D() const;

    // Сеттеры (при изменении линии нужно обновлять сцену и уведомлять о модификации)
    void setStart(const QPointF& p) { m_startPoint = Point3D(p); update(); emit modified(); }
    void setEnd(const QPointF& p)   { m_endPoint = Point3D(p); update(); emit modified(); }
    void setStart3D(const Point3D& p) { m_startPoint = p; update(); emit modified(); }
    void setEnd3D(const Point3D& p) { m_endPoint = p; update(); emit modified(); }

    // Трансформации, влияющие на геометрию линии
    void translate(double tx, double ty) override;
    void rotate(double angleDegrees) override;
    void scale(double sx, double sy) override;

signals:
    void modified();

private:
    Point3D m_startPoint;
    Point3D m_endPoint;
    
    // Константы для отрисовки
    static constexpr double HANDLE_SIZE = 8.0;
    static constexpr double HANDLE_HIT_RADIUS = 8.0;
    
    // Вспомогательные методы
    void drawHandles(QPainter* painter) const;
    QPointF getHandlePosition(int handleIndex) const;
};

#endif // LINEOBJECT_H
