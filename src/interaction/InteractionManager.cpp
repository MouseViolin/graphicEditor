#include "InteractionManager.h"
#include "../graphics/LineObject.h"
#include "../ui/CustomGraphicsScene.h"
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

void InteractionManager::handleMousePress(const QPointF& scenePos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers)
{
    if (button != Qt::LeftButton) return;
    
    qDebug() << "handleMousePress: scenePos=" << scenePos << "mode=" << static_cast<int>(m_currentMode);
    m_lastMousePos = scenePos;
    
    switch (m_currentMode) {
        case InteractionMode::Select:
            handleSelectModePress(scenePos, modifiers);
            break;
            
        case InteractionMode::Create:
            handleCreateModePress(scenePos);
            break;
            
        case InteractionMode::Edit:
            handleEditModePress(scenePos, modifiers);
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
            if (m_isRubberSelecting) {
                if (auto* customScene = dynamic_cast<CustomGraphicsScene*>(m_scene)) {
                    customScene->setSelectionRect(QRectF(m_rubberStart, scenePos), true);
                }
            } else if (m_isDraggingSelection && !m_selectedObjects.isEmpty()) {
                QPointF delta = scenePos - m_lastMousePos;
                for (auto* o : m_selectedObjects) {
                    if (o) o->translate(delta.x(), delta.y());
                }
                if (!m_selectedObjects.isEmpty()) {
                    emit objectModified(m_selectedObjects.first());
                }
                m_lastMousePos = scenePos;
            }
            break;
            
        case InteractionMode::Create:
            handleCreateModeMove(scenePos);
            break;
            
        case InteractionMode::Edit:
            if (m_isRubberSelecting) {
                if (auto* customScene = dynamic_cast<CustomGraphicsScene*>(m_scene)) {
                    customScene->setSelectionRect(QRectF(m_rubberStart, scenePos), true);
                }
            } else if (m_isEditing) {
                updateEditingHandle(scenePos);
            } else if (m_isDraggingSelection && !m_selectedObjects.isEmpty()) {
                QPointF delta = scenePos - m_lastMousePos;
                for (auto* o : m_selectedObjects) {
                    if (o) o->translate(delta.x(), delta.y());
                }
                if (!m_selectedObjects.isEmpty()) {
                    emit objectModified(m_selectedObjects.first());
                }
                m_lastMousePos = scenePos;
            }
            break;
            
        case InteractionMode::Delete:
            // В режиме удаления ничего не делаем при движении мыши
            break;
    }
}

void InteractionManager::handleMouseRelease(const QPointF& scenePos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers)
{
    if (button != Qt::LeftButton) return;
    
    switch (m_currentMode) {
        case InteractionMode::Select:
            if (m_isRubberSelecting) {
                QRectF rect(m_rubberStart, scenePos);
                QList<GraphicObject*> objs;
                for (QGraphicsItem* item : m_scene->items(rect.normalized())) {
                    if (auto* obj = dynamic_cast<GraphicObject*>(item)) {
                        objs.append(obj);
                    }
                }
                selectObjects(objs);
                m_isRubberSelecting = false;
                if (auto* customScene = dynamic_cast<CustomGraphicsScene*>(m_scene)) {
                    customScene->clearSelectionRect();
                }
            }
            break;
            
        case InteractionMode::Create:
            handleCreateModeRelease(scenePos);
            break;
            
        case InteractionMode::Edit:
            if (m_isRubberSelecting) {
                QRectF rect(m_rubberStart, scenePos);
                QList<GraphicObject*> objs;
                for (QGraphicsItem* item : m_scene->items(rect.normalized())) {
                    if (auto* obj = dynamic_cast<GraphicObject*>(item)) {
                        objs.append(obj);
                    }
                }
                selectObjects(objs);
                m_isRubberSelecting = false;
                if (auto* customScene = dynamic_cast<CustomGraphicsScene*>(m_scene)) {
                    customScene->clearSelectionRect();
                }
            } else {
                handleEditModeRelease(scenePos);
            }
            break;
            
        case InteractionMode::Delete:
            // В режиме удаления ничего не делаем при отпускании мыши
            break;
    }
    
    // Сбрасываем состояние редактирования/перетаскивания
    m_isEditing = false;
    m_editingHandleIndex = -1;
    m_isDraggingSelection = false;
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

void InteractionManager::selectObjects(const QList<GraphicObject*>& objects)
{
    // Clear previous
    for (auto* o : m_selectedObjects) {
        if (o) o->setHighlighted(false);
    }
    m_selectedObjects = objects;

    // Set highlighted
    for (auto* o : m_selectedObjects) {
        if (o) o->setHighlighted(true);
    }

    // Keep single selectedObject as first for compatibility
    m_selectedObject = m_selectedObjects.isEmpty() ? nullptr : m_selectedObjects.first();
    emit objectSelected(m_selectedObject);
    updateStatusBar();
}

void InteractionManager::clearSelection()
{
    for (auto* o : m_selectedObjects) {
        if (o) o->setHighlighted(false);
    }
    m_selectedObjects.clear();
    selectObject(nullptr);
}

void InteractionManager::startCreatingLine(const QPointF& scenePos)
{
    qDebug() << "startCreatingLine scenePos=" << scenePos;
    m_creationStartPoint = scenePos;

    m_creatingObject = new LineObject(scenePos, scenePos);
    m_scene->addItem(m_creatingObject);
}

void InteractionManager::updateCreatingLine(const QPointF& scenePos)
{
    if (!m_creatingObject) return;

    // Обновляем конец линии в координатах сцены
    LineObject* line = static_cast<LineObject*>(m_creatingObject);
    line->setPoints(m_creationStartPoint, scenePos);
}

void InteractionManager::finishCreatingLine(const QPointF& scenePos)
{
    if (!m_creatingObject) return;

    LineObject* line = static_cast<LineObject*>(m_creatingObject);
    line->setPoints(m_creationStartPoint, scenePos);

    emit objectCreated(line);
    selectObject(line);

    emit objectModified(line);

    m_creatingObject = nullptr;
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

void InteractionManager::handleSelectModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers)
{
    GraphicObject* obj = findObjectAt(scenePos);
    if (obj) {
        if (modifiers & Qt::ShiftModifier) {
            // Toggle in multi-selection
            if (m_selectedObjects.contains(obj)) {
                m_selectedObjects.removeOne(obj);
                obj->setHighlighted(false);
            } else {
                m_selectedObjects.append(obj);
                obj->setHighlighted(true);
            }
            m_selectedObject = m_selectedObjects.isEmpty() ? nullptr : m_selectedObjects.first();
            emit objectSelected(m_selectedObject);
            updateStatusBar();
            m_isDraggingSelection = true;
        } else {
            selectObject(obj);
            m_selectedObjects = { obj };
            m_isDraggingSelection = true;
        }
    } else {
        // Start rubber-band selection only with Shift, otherwise just clear selection
        if (modifiers & Qt::ShiftModifier) {
            m_isRubberSelecting = true;
            m_rubberStart = scenePos;
            if (auto* customScene = dynamic_cast<CustomGraphicsScene*>(m_scene)) {
                customScene->setSelectionRect(QRectF(m_rubberStart, m_rubberStart), true);
            }
        } else {
            clearSelection();
        }
    }
}

void InteractionManager::handleCreateModePress(const QPointF& scenePos)
{
    if (!m_creatingObject) {
        QPointF correctedPos = scenePos;
        correctedPos.rx() += 150;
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

void InteractionManager::handleEditModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers)
{
    GraphicObject* obj = findObjectAt(scenePos);
    
    if (obj && obj->canEdit()) {
        // Alt-click: pick sub-object under a group without ungrouping
        if (modifiers & Qt::AltModifier) {
            QGraphicsItem* top = m_scene->itemAt(scenePos, QTransform());
            QList<QGraphicsItem*> itemsAt = m_scene->items(scenePos);
            for (QGraphicsItem* it : itemsAt) {
                if (it == top) continue;
                if (auto* sub = dynamic_cast<GraphicObject*>(it)) { obj = sub; break; }
            }
        }

        selectObject(obj);
        m_selectedObjects = { obj };

        // Проверяем попадание в ручки редактирования
        int handleIndex = obj->getHandleAt(scenePos);
        if (handleIndex >= 0) {
            startEditingHandle(handleIndex);
        } else {
            // allow body-drag in edit mode
            m_isDraggingSelection = true;
        }
    } else {
        // Start rubber-band in edit mode only with Shift; otherwise clear selection
        if (modifiers & Qt::ShiftModifier) {
            m_isRubberSelecting = true;
            m_rubberStart = scenePos;
            if (auto* customScene = dynamic_cast<CustomGraphicsScene*>(m_scene)) {
                customScene->setSelectionRect(QRectF(m_rubberStart, m_rubberStart), true);
            }
        } else {
            clearSelection();
        }
    }
}

void InteractionManager::handleEditModeMove(const QPointF& scenePos)
{
    if (m_isEditing) {
        updateEditingHandle(scenePos);
    } else if (m_isDraggingSelection && !m_selectedObjects.isEmpty()) {
        QPointF delta = scenePos - m_lastMousePos;
        for (auto* o : m_selectedObjects) {
            if (o) o->translate(delta.x(), delta.y());
        }
        if (!m_selectedObjects.isEmpty()) {
            emit objectModified(m_selectedObjects.first());
        }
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
