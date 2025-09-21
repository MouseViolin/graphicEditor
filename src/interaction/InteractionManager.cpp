#include "InteractionManager.h"
#include "../graphics/LineObject.h"
#include <QDebug>
#include <QGraphicsItem>

InteractionManager::InteractionManager(QGraphicsScene* scene, QObject* parent)
    : QObject(parent)
    , m_scene(scene)
    , m_currentMode(InteractionMode::Select)
    , m_selectedObject(nullptr)
    , m_creatingObject(nullptr)
    , m_isEditing(false)
    , m_editingHandleIndex(-1)
{
}

void InteractionManager::setMode(InteractionMode mode)
{
    if (m_currentMode != mode) {
        m_currentMode = mode;
        
        // Сбрасываем состояние при смене режима
        clearSelection();
        m_isEditing = false;
        m_editingHandleIndex = -1;
        
        // Уведомляем о смене режима
        QString modeName;
        switch (mode) {
            case InteractionMode::Select: modeName = "Select"; break;
            case InteractionMode::Create: modeName = "Create"; break;
            case InteractionMode::Edit: modeName = "Edit"; break;
            case InteractionMode::Delete: modeName = "Delete"; break;
        }
        emit statusChanged(QString("Mode: %1").arg(modeName));
    }
}

void InteractionManager::handleMousePress(const QPointF& scenePos, Qt::MouseButton button)
{
    if (button != Qt::LeftButton) return;
    
    qDebug() << "handleMousePress: scenePos=" << scenePos << "mode=" << static_cast<int>(m_currentMode);
    m_lastMousePos = scenePos;
    
    switch (m_currentMode) {
        case InteractionMode::Select:
            handleSelectModePress(scenePos);
            break;
            
        case InteractionMode::Create:
            handleCreateModePress(scenePos);
            break;
            
        case InteractionMode::Edit:
            handleEditModePress(scenePos);
            break;
            
        case InteractionMode::Delete:
            handleDeleteModePress(scenePos);
            break;
    }
}

void InteractionManager::handleMouseMove(const QPointF& scenePos)
{
    switch (m_currentMode) {
        case InteractionMode::Select:
            // В режиме выбора ничего не делаем при движении мыши
            break;
            
        case InteractionMode::Create:
            handleCreateModeMove(scenePos);
            break;
            
        case InteractionMode::Edit:
            handleEditModeMove(scenePos);
            break;
            
        case InteractionMode::Delete:
            // В режиме удаления ничего не делаем при движении мыши
            break;
    }
}

void InteractionManager::handleMouseRelease(const QPointF& scenePos, Qt::MouseButton button)
{
    if (button != Qt::LeftButton) return;
    
    switch (m_currentMode) {
        case InteractionMode::Select:
            // В режиме выбора ничего не делаем при отпускании мыши
            break;
            
        case InteractionMode::Create:
            handleCreateModeRelease(scenePos);
            break;
            
        case InteractionMode::Edit:
            handleEditModeRelease(scenePos);
            break;
            
        case InteractionMode::Delete:
            // В режиме удаления ничего не делаем при отпускании мыши
            break;
    }
    
    // Сбрасываем состояние редактирования
    m_isEditing = false;
    m_editingHandleIndex = -1;
}

void InteractionManager::selectObject(GraphicObject* obj)
{
    if (m_selectedObject != obj) {
        // Снимаем выделение с предыдущего объекта
        if (m_selectedObject) {
            m_selectedObject->setHighlighted(false);
        }
        
        m_selectedObject = obj;
        
        // Выделяем новый объект
        if (m_selectedObject) {
            m_selectedObject->setHighlighted(true);
        }
        
        emit objectSelected(m_selectedObject);
        updateStatusBar();
    }
}

void InteractionManager::clearSelection()
{
    selectObject(nullptr);
}

void InteractionManager::startCreatingLine(const QPointF& startPoint)
{
    qDebug() << "startCreatingLine: startPoint=" << startPoint;
    m_creationStartPoint = startPoint;
    m_creatingObject = new LineObject(startPoint, startPoint);
    
    // ВАЖНО: Устанавливаем позицию объекта в (0,0) чтобы локальные 
    // координаты совпадали с координатами сцены
    m_creatingObject->setPos(0, 0);
    
    m_scene->addItem(m_creatingObject);
    qDebug() << "Created line object:" << m_creatingObject;
}

void InteractionManager::updateCreatingLine(const QPointF& currentPoint)
{
    if (m_creatingObject && m_creatingObject->getObjectName() == "Line") {
        LineObject* line = static_cast<LineObject*>(m_creatingObject);
        // Используем координаты сцены напрямую, так как объект находится в (0,0)
        line->setPoints(m_creationStartPoint, currentPoint);
    }
}

void InteractionManager::finishCreatingLine(const QPointF& endPoint)
{
    if (m_creatingObject && m_creatingObject->getObjectName() == "Line") {
        LineObject* line = static_cast<LineObject*>(m_creatingObject);
        line->setPoints(m_creationStartPoint, endPoint);
        
        emit objectCreated(m_creatingObject);
        selectObject(m_creatingObject);
        
        m_creatingObject = nullptr;
    }
}

void InteractionManager::startEditingHandle(int handleIndex)
{
    m_isEditing = true;
    m_editingHandleIndex = handleIndex;
}

void InteractionManager::updateEditingHandle(const QPointF& scenePos)
{
    if (m_isEditing && m_selectedObject && m_editingHandleIndex >= 0) {
        m_selectedObject->moveHandle(m_editingHandleIndex, scenePos);
        emit objectModified(m_selectedObject);
        updateStatusBar();
    }
}

void InteractionManager::finishEditingHandle()
{
    m_isEditing = false;
    m_editingHandleIndex = -1;
}

GraphicObject* InteractionManager::findObjectAt(const QPointF& scenePos) const
{
    QGraphicsItem* item = m_scene->itemAt(scenePos, QTransform());
    qDebug() << "findObjectAt: scenePos=" << scenePos << "item=" << item;
    if (item) {
        GraphicObject* obj = dynamic_cast<GraphicObject*>(item);
        qDebug() << "dynamic_cast result:" << obj;
        return obj;
    }
    return nullptr;
}

void InteractionManager::updateObjectTree()
{
    // Этот метод будет реализован в главном окне
    // Здесь мы только уведомляем о необходимости обновления
}

void InteractionManager::updateStatusBar()
{
    if (m_selectedObject) {
        emit statusChanged(m_selectedObject->getObjectInfo());
    } else {
        emit statusChanged("No object selected");
    }
}

// Реализация обработчиков для разных режимов

void InteractionManager::handleSelectModePress(const QPointF& scenePos)
{
    GraphicObject* obj = findObjectAt(scenePos);
    selectObject(obj);
}

void InteractionManager::handleCreateModePress(const QPointF& scenePos)
{
    if (!m_creatingObject) {
        startCreatingLine(scenePos);
    }
}

void InteractionManager::handleCreateModeMove(const QPointF& scenePos)
{
    if (m_creatingObject) {
        updateCreatingLine(scenePos);
    }
}

void InteractionManager::handleCreateModeRelease(const QPointF& scenePos)
{
    if (m_creatingObject) {
        finishCreatingLine(scenePos);
    }
}

void InteractionManager::handleEditModePress(const QPointF& scenePos)
{
    GraphicObject* obj = findObjectAt(scenePos);
    
    if (obj && obj->canEdit()) {
        selectObject(obj);
        
        // Проверяем попадание в ручки редактирования
        int handleIndex = obj->getHandleAt(scenePos);
        if (handleIndex >= 0) {
            startEditingHandle(handleIndex);
        }
    } else if (obj) {
        selectObject(obj);
    } else {
        clearSelection();
    }
}

void InteractionManager::handleEditModeMove(const QPointF& scenePos)
{
    if (m_isEditing) {
        updateEditingHandle(scenePos);
    }
}

void InteractionManager::handleEditModeRelease(const QPointF& scenePos)
{
    Q_UNUSED(scenePos);
    finishEditingHandle();
}

void InteractionManager::handleDeleteModePress(const QPointF& scenePos)
{
    GraphicObject* obj = findObjectAt(scenePos);
    if (obj) {
        m_scene->removeItem(obj);
        emit objectDeleted(obj);
        delete obj;
        clearSelection();
    }
}
