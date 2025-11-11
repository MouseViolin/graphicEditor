#ifndef INTERACTIONMANAGER_H
#define INTERACTIONMANAGER_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QPointF>
#include <QMouseEvent>
#include "../graphics/GraphicObject.h"
#include "../graphics/ManipulatorGizmo.h"

/**
 * @brief Перечисление режимов взаимодействия
 */
enum class InteractionMode {
    Select,     // Режим выбора объектов
    Create,     // Режим создания объектов
    Edit,       // Режим редактирования объектов
    Delete,     // Режим удаления объектов
    Move,       // Режим перемещения объектов
    Rotate,     // Режим вращения объектов
    Scale,      // Режим масштабирования объектов
    Mirror      // Режим зеркалирования объектов
};

/**
 * @brief Перечисление типов создаваемых объектов
 */
enum class CreateObjectType {
    Point,      // Создание точки
    Line        // Создание линии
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
    
    // Управление типом создаваемого объекта
    void setCreateObjectType(CreateObjectType type);
    CreateObjectType getCreateObjectType() const { return m_createObjectType; }
    
    // Обработка событий мыши
    void handleMousePress(const QPointF& scenePos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers = Qt::NoModifier);
    void handleMouseMove(const QPointF& scenePos);
    void handleMouseRelease(const QPointF& scenePos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers = Qt::NoModifier);
    
    // Обработка клавиатуры для ограничения движения по осям
    void handleKeyPress(Qt::Key key);
    void handleKeyRelease(Qt::Key key);
    
    // Управление выделением
    void selectObject(GraphicObject* obj);
    void selectObjects(const QList<GraphicObject*>& objects);
    const QList<GraphicObject*>& getSelectedObjects() const { return m_selectedObjects; }
    GraphicObject* getSelectedObject() const { return m_selectedObject; }
    void clearSelection();
    
    // Создание объектов
    void startCreatingPoint(const QPointF& position);
    void startCreatingLine(const QPointF& startPoint);
    void updateCreatingLine(const QPointF& currentPoint);
    void finishCreatingLine(const QPointF& endPoint);
    
    // Редактирование объектов
    void startEditingHandle(int handleIndex);
    void updateEditingHandle(const QPointF& scenePos);
    void finishEditingHandle();
    
    // Работа с манипулятором
    void updateGizmo();
    ManipulatorGizmo* getGizmo() const { return m_gizmo; }
    bool isDraggingAxis() const { return m_isDraggingAxis; }
    int getActiveAxis() const { return m_activeAxis; }
    
    // Показать мини-манипулятор для конца линии
    void showEndpointGizmo(bool start, bool visible);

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
    CreateObjectType m_createObjectType;
    
    // Состояние выделения
    GraphicObject* m_selectedObject;
    QList<GraphicObject*> m_selectedObjects;
    bool m_isRubberSelecting = false;
    QPointF m_rubberStart;
    bool m_isDraggingSelection = false;
    
    // Состояние создания объектов
    GraphicObject* m_creatingObject;
    QPointF m_creationStartPoint;
    
    // Состояние редактирования
    bool m_isEditing;
    int m_editingHandleIndex;
    QPointF m_lastMousePos;
    Qt::KeyboardModifiers m_activeModifiers = Qt::NoModifier;
    
    // Манипулятор (трinога)
    ManipulatorGizmo* m_gizmo;
    ManipulatorGizmo* m_startGizmo;  // Манипулятор для начала линии
    ManipulatorGizmo* m_endGizmo;    // Манипулятор для конца линии
    ManipulatorGizmo* m_activeGizmo; // Текущий активный манипулятор
    bool m_isDraggingAxis;
    int m_activeAxis;
    
    // Ограничение движения по осям через клавиши
    int m_constraintAxis; // -1 = нет ограничения, 0=X, 1=Y, 2=Z
    
    // Скрыть мини-манипуляторы
    void hideEndpointGizmos();
    
    // Проверка попадания в защищенную область мини-манипуляторов
    bool isInGizmoProtectedArea(const QPointF& scenePos) const;
    
    // Счетчик кликов для переключения режима выделения
    int m_clickCounter;
    QPointF m_lastClickPos;
    qint64 m_lastClickTime;
    
    // Вспомогательные методы
    GraphicObject* findObjectAt(const QPointF& scenePos) const;
    GraphicObject* findObjectAtWithModifiers(const QPointF& scenePos, Qt::KeyboardModifiers modifiers) const;
    void updateObjectTree();
    void updateStatusBar();
    
    // Обработчики для разных режимов
    void handleSelectModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers);
    void handleCreateModePress(const QPointF& scenePos);
    void handleCreateModeMove(const QPointF& scenePos);
    void handleCreateModeRelease(const QPointF& scenePos);
    void handleEditModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers);
    void handleEditModeMove(const QPointF& scenePos);
    void handleEditModeRelease(const QPointF& scenePos);
    void handleDeleteModePress(const QPointF& scenePos);
    
    // Обработчики для режимов трансформации
    void handleTransformModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers);
    void handleTransformModeMove(const QPointF& scenePos);
    void handleTransformModeRelease(const QPointF& scenePos, Qt::KeyboardModifiers modifiers);
    void applyMirrorTransform(GraphicObject* obj);
};

#endif // INTERACTIONMANAGER_H
