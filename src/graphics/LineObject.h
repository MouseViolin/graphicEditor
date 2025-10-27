#ifndef LINEOBJECT_H
#define LINEOBJECT_H

#include "GraphicObject.h"
#include <QPointF>
#include <QLineF>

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
    QPointF getStartPoint() const { return m_startPoint; }
    QPointF getEndPoint() const { return m_endPoint; }
    
    // Получение трансформированных координат
    QPointF getTransformedStart() const;
    QPointF getTransformedEnd() const;
    QPointF getLocalPoint(const QPointF& scenePoint) const;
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
    QPointF getStart() const { return m_startPoint; }
    QPointF getEnd() const { return m_endPoint; }

    // Сеттеры (при изменении линии нужно обновлять сцену и уведомлять о модификации)
    void setStart(const QPointF& p) { m_startPoint = p; update(); emit modified(); }
    void setEnd(const QPointF& p)   { m_endPoint = p; update(); emit modified(); }

    // Трансформации, влияющие на геометрию линии
    void translate(double tx, double ty) override;
    void rotate(double angleDegrees) override;
    void scale(double sx, double sy) override;

signals:
    void modified();

private:
    QPointF m_startPoint;
    QPointF m_endPoint;
    QPointF scenePoint;
    
    // Константы для отрисовки
    static constexpr double HANDLE_SIZE = 8.0;
    static constexpr double HANDLE_HIT_RADIUS = 8.0;
    
    // Вспомогательные методы
    void drawHandles(QPainter* painter) const;
    QPointF getHandlePosition(int handleIndex) const;
};

#endif // LINEOBJECT_H
