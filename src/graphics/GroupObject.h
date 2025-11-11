#ifndef GROUPOBJECT_H
#define GROUPOBJECT_H

#include "GraphicObject.h"
#include <QList>
#include <QMenu>

/**
 * @brief Класс для группировки графических объектов
 * 
 * Позволяет объединять несколько объектов в одну группу,
 * которая может содержать другие группы (иерархическая группировка)
 */
class GroupObject : public GraphicObject
{
    Q_OBJECT

public:
    explicit GroupObject(const QList<GraphicObject*>& objects, QGraphicsItem* parent = nullptr);
    virtual ~GroupObject();

    // Управление объектами в группе
    void addObject(GraphicObject* obj);
    void removeObject(GraphicObject* obj);
    QList<GraphicObject*> getObjects() const { return m_objects; }
    int getObjectCount() const { return m_objects.size(); }
    
    // Разгруппировка
    QList<GraphicObject*> ungroup();
    
    // Геометрические методы
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
    
    // Методы редактирования
    bool canEdit() const override { return true; }
    QList<QPointF> getEditHandles() const override;
    int getHandleAt(const QPointF& scenePos) const override;
    void moveHandle(int handleIndex, const QPointF& scenePos) override;
    
    // Информация об объекте
    QString getObjectName() const override { return "Group"; }
    QString getObjectInfo() const override;
    
    // Методы группировки
    bool canGroup() const override { return true; }
    bool isGroup() const { return true; }
    // Пересчитать границы после изменения дочерних объектов
    void recalculateBounds();
    
    // Трансформации группы
    void translate(double tx, double ty) override;
    void rotate(double angleDegrees) override;
    void scale(double sx, double sy) override;

private:
    QList<GraphicObject*> m_objects;
    
    // Обновление позиций объектов в группе
    void updateObjectsPositions();
    void calculateBounds();
    
    QRectF m_groupBounds;
    
    static constexpr double HANDLE_SIZE = 8.0;
    static constexpr double HANDLE_HIT_RADIUS = 8.0;
    
    void drawHandles(QPainter* painter) const;
    QPointF getHandlePosition(int handleIndex) const;
};

#endif // GROUPOBJECT_H