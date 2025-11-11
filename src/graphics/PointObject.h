#ifndef POINTOBJECT_H
#define POINTOBJECT_H

#include "GraphicObject.h"
#include "Point3D.h"

/**
 * @brief Класс для представления точки в 3D пространстве
 * 
 * Поддерживает:
 * - Создание точки по координатам
 * - Матричные трансформации
 * - Выделение и подсветку
 * - Редактирование позиции
 */
class PointObject : public GraphicObject
{
    Q_OBJECT

public:
    explicit PointObject(const QPointF& position, QGraphicsItem* parent = nullptr);
    explicit PointObject(const Point3D& position, QGraphicsItem* parent = nullptr);
    virtual ~PointObject() = default;

    // Основные методы
    void setPosition(const QPointF& position);
    void setPosition3D(const Point3D& position);
    QPointF getPosition() const { return m_position.toPointF(); }
    Point3D getPosition3D() const { return m_position; }
    
    // Получение трансформированных координат
    QPointF getTransformedPosition() const;
    QPointF getPositionWithZ() const;
    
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
    QString getObjectName() const override { return "Point"; }
    QString getObjectInfo() const override;
    
    // Трансформации
    void translate(double tx, double ty) override;
    void rotate(double angleDegrees) override;
    void scale(double sx, double sy) override;

signals:
    void modified();

private:
    Point3D m_position;
    
    // Константы для отрисовки
    static constexpr double POINT_SIZE = 6.0;
    static constexpr double HANDLE_SIZE = 8.0;
    static constexpr double HANDLE_HIT_RADIUS = 12.0;
    
    // Вспомогательные методы
    void drawHandles(QPainter* painter) const;
};

#endif // POINTOBJECT_H
