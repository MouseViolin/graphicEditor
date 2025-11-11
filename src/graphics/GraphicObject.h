#ifndef GRAPHICOBJECT_H
#define GRAPHICOBJECT_H

#include <QGraphicsObject>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QPainterPath>
#include "../math/TransformMatrix.h"

/**
 * @brief Базовый класс для всех графических объектов
 * 
 * Предоставляет общий интерфейс для:
 * - Матричных трансформаций
 * - Выделения объектов
 * - Получения геометрической информации
 * - Отрисовки
 */
class GraphicObject : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit GraphicObject(QGraphicsItem* parent = nullptr);
    virtual ~GraphicObject() = default;

    // Основные методы трансформации
    void setTransform(const TransformMatrix& transform);
    TransformMatrix getTransform() const { return m_transform; }
    
    // Применение трансформаций
    virtual void translate(double tx, double ty);
    virtual void rotate(double angleDegrees);
    virtual void scale(double sx, double sy);
    
    // Получение трансформированных координат
    QPointF getTransformedPoint(const QPointF& localPoint) const;
    QPointF getLocalPoint(const QPointF& scenePoint) const;
    
    // Выделение объекта
    void setHighlighted(bool highlighted);
    bool isHighlighted() const { return m_isHighlighted; }
    
    // Получение информации об объекте
    virtual QString getObjectName() const = 0;
    virtual QString getObjectInfo() const = 0;
    
    // Геометрические методы (должны быть переопределены в наследниках)
    virtual QRectF boundingRect() const override = 0;
    virtual QPainterPath shape() const override = 0;
    virtual void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override = 0;
    
    // Методы для редактирования (должны быть переопределены в наследниках)
    virtual bool canEdit() const { return false; }
    virtual QList<QPointF> getEditHandles() const { return QList<QPointF>(); }
    virtual int getHandleAt(const QPointF& scenePos) const { return -1; }
    virtual void moveHandle(int handleIndex, const QPointF& scenePos) { Q_UNUSED(handleIndex); Q_UNUSED(scenePos); }
    
    // Методы для группировки
    virtual bool canGroup() const { return true; }
    virtual void setGrouped(bool grouped) { m_isGrouped = grouped; }
    bool isGrouped() const { return m_isGrouped; }

protected:
    // Настройка стилей
    void setDefaultPen(const QPen& pen) { m_defaultPen = pen; }
    void setHighlightPen(const QPen& pen) { m_highlightPen = pen; }
    QPen getCurrentPen() const { return m_isHighlighted ? m_highlightPen : m_defaultPen; }
    
    // Обновление объекта
    void updateObject();

private:
    TransformMatrix m_transform;
    bool m_isHighlighted;
    bool m_isGrouped;
    QPen m_defaultPen;
    QPen m_highlightPen;
};

#endif // GRAPHICOBJECT_H
