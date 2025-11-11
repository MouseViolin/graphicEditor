#ifndef MANIPULATORGIZMO_H
#define MANIPULATORGIZMO_H

#include <QGraphicsItem>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QVector3D>

class GraphicObject;

/**
 * @brief Класс для отображения манипулятора (трinога) для перемещения объектов в 3D
 * 
 * Отображает три стрелки (X, Y, Z оси), за которые можно тянуть для перемещения объекта
 */
class ManipulatorGizmo : public QGraphicsItem
{
public:
    explicit ManipulatorGizmo(QGraphicsItem* parent = nullptr);
    virtual ~ManipulatorGizmo() = default;
    
    // Установка целевого объекта для манипуляции
    void setTargetObject(GraphicObject* obj);
    GraphicObject* getTargetObject() const { return m_targetObject; }
    
    // Проверка попадания в ось
    int getAxisAt(const QPointF& scenePos) const;
    
    // Проверка попадания в манипулятор (центр или любая ось)
    bool containsPoint(const QPointF& scenePos) const;
    
    // Получить расширенную область вокруг манипулятора
    QRectF getExpandedBounds() const;
    
    // Получение направления оси
    QVector3D getAxisDirection(int axis) const;
    
    // Геометрические методы
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
    
    // Обновление позиции на основе целевого объекта
    void updatePosition();
    
    // Получение/установка позиции
    QPointF getPosition() const { return m_position; }
    void setPosition(const QPointF& position);
    
    // Установка целевой позиции (для концов линии)
    void setTargetPosition(const QPointF& position);
    
    // Размер манипулятора
    double getSize() const { return m_size; }
    void setSize(double size) { m_size = size; update(); }
    
    // Видимость осей
    void setAxisVisible(int axis, bool visible);
    bool isAxisVisible(int axis) const;
    
    // Цвета осей
    void setAxisColor(int axis, const QColor& color);
    QColor getAxisColor(int axis) const;
    
    // Текущая активная ось
    void setActiveAxis(int axis);
    int getActiveAxis() const { return m_activeAxis; }

private:
    GraphicObject* m_targetObject;
    QPointF m_position;
    double m_size;
    
    // Цвета для осей (X - красный, Y - зеленый, Z - синий)
    QColor m_axisColors[3];
    bool m_axisVisible[3];
    int m_activeAxis;
    
    // Константы
    static constexpr double DEFAULT_SIZE = 80.0;
    static constexpr double ARROW_LENGTH = 50.0;  // Уменьшена длина
    static constexpr double ARROW_WIDTH = 8.0;
    static constexpr double HIT_RADIUS = 25.0;    // Увеличена область захвата
    
    // Вспомогательные методы
    void drawAxis(QPainter* painter, int axis, const QColor& color);
    QPointF getAxisEndPoint(int axis) const;
    QPainterPath getAxisPath(int axis) const;
    double getDistanceToAxis(const QPointF& point, int axis) const;
};

#endif // MANIPULATORGIZMO_H

