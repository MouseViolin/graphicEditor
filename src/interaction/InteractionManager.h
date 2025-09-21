#ifndef INTERACTIONMANAGER_H
#define INTERACTIONMANAGER_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QPointF>
#include <QMouseEvent>
#include "../graphics/GraphicObject.h"

/**
 * @brief Перечисление режимов взаимодействия
 */
enum class InteractionMode {
    Select,     // Режим выбора объектов
    Create,     // Режим создания объектов
    Edit,       // Режим редактирования объектов
    Delete      // Режим удаления объектов
};

/**
 * @brief Класс для управления взаимодействием с графическими объектами
 * 
 * Отвечает за:
 * - Обработку событий мыши
 * - Переключение режимов взаимодействия
 * - Выделение объектов
 * - Редактирование объектов
 * - Создание новых объектов
 */
class InteractionManager : public QObject
{
    Q_OBJECT

public:
    explicit InteractionManager(QGraphicsScene* scene, QObject* parent = nullptr);
    virtual ~InteractionManager() = default;

    // Управление режимами
    void setMode(InteractionMode mode);
    InteractionMode getMode() const { return m_currentMode; }
    
    // Обработка событий мыши
    void handleMousePress(const QPointF& scenePos, Qt::MouseButton button);
    void handleMouseMove(const QPointF& scenePos);
    void handleMouseRelease(const QPointF& scenePos, Qt::MouseButton button);
    
    // Управление выделением
    void selectObject(GraphicObject* obj);
    GraphicObject* getSelectedObject() const { return m_selectedObject; }
    void clearSelection();
    
    // Создание объектов
    void startCreatingLine(const QPointF& startPoint);
    void updateCreatingLine(const QPointF& currentPoint);
    void finishCreatingLine(const QPointF& endPoint);
    
    // Редактирование объектов
    void startEditingHandle(int handleIndex);
    void updateEditingHandle(const QPointF& scenePos);
    void finishEditingHandle();

signals:
    // Сигналы для уведомления о изменениях
    void objectSelected(GraphicObject* obj);
    void objectCreated(GraphicObject* obj);
    void objectDeleted(GraphicObject* obj);
    void objectModified(GraphicObject* obj);
    void statusChanged(const QString& status);

private:
    QGraphicsScene* m_scene;
    InteractionMode m_currentMode;
    
    // Состояние выделения
    GraphicObject* m_selectedObject;
    
    // Состояние создания объектов
    GraphicObject* m_creatingObject;
    QPointF m_creationStartPoint;
    
    // Состояние редактирования
    bool m_isEditing;
    int m_editingHandleIndex;
    QPointF m_lastMousePos;
    
    // Вспомогательные методы
    GraphicObject* findObjectAt(const QPointF& scenePos) const;
    void updateObjectTree();
    void updateStatusBar();
    
    // Обработчики для разных режимов
    void handleSelectModePress(const QPointF& scenePos);
    void handleCreateModePress(const QPointF& scenePos);
    void handleCreateModeMove(const QPointF& scenePos);
    void handleCreateModeRelease(const QPointF& scenePos);
    void handleEditModePress(const QPointF& scenePos);
    void handleEditModeMove(const QPointF& scenePos);
    void handleEditModeRelease(const QPointF& scenePos);
    void handleDeleteModePress(const QPointF& scenePos);
};

#endif // INTERACTIONMANAGER_H
