#include "InteractionManager.h"
#include "../graphics/LineObject.h"
#include "../graphics/PointObject.h"
#include "../ui/CustomGraphicsScene.h"
#include <QDebug>
#include <QGraphicsItem>
#include <QDateTime>
#include <cmath>

InteractionManager::InteractionManager(QGraphicsScene* scene, QObject* parent)
    : QObject(parent)
    , m_scene(scene)
    , m_currentMode(InteractionMode::Select)
    , m_createObjectType(CreateObjectType::Point)
    , m_selectedObject(nullptr)
    , m_creatingObject(nullptr)
    , m_isEditing(false)
    , m_editingHandleIndex(-1)
    , m_gizmo(nullptr)
    , m_startGizmo(nullptr)
    , m_endGizmo(nullptr)
    , m_activeGizmo(nullptr)
    , m_isDraggingAxis(false)
    , m_activeAxis(-1)
    , m_constraintAxis(-1)
    , m_clickCounter(0)
{
    // Отключаем триноги/манипуляторы
    m_gizmo = nullptr;
    m_startGizmo = nullptr;
    m_endGizmo = nullptr;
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
            case InteractionMode::Move: modeName = "Move"; break;
            case InteractionMode::Rotate: modeName = "Rotate"; break;
            case InteractionMode::Scale: modeName = "Scale"; break;
            case InteractionMode::Mirror: modeName = "Mirror"; break;
        }
        emit statusChanged(QString("Mode: %1").arg(modeName));
    }
}

void InteractionManager::setCreateObjectType(CreateObjectType type)
{
    m_createObjectType = type;
    
    QString typeName;
    switch (type) {
        case CreateObjectType::Point: typeName = "Point"; break;
        case CreateObjectType::Line: typeName = "Line"; break;
    }
    emit statusChanged(QString("Create mode: %1").arg(typeName));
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
            
        case InteractionMode::Move:
        case InteractionMode::Rotate:
        case InteractionMode::Scale:
        case InteractionMode::Mirror:
            handleTransformModePress(scenePos, modifiers);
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
            } else if (m_isDraggingAxis) {
                if (m_activeAxis >= 0 && m_activeGizmo) {
                    // Движение вдоль выбранной оси триноги
                    QVector3D axisDir = m_activeGizmo->getAxisDirection(m_activeAxis);
                    QPointF delta = scenePos - m_lastMousePos;
                    
                    // Если нажата клавиша ограничения оси, применяем ограничение
                    int axisToUse = m_constraintAxis >= 0 ? m_constraintAxis : m_activeAxis;
                    
                    // Проекция дельты на направление оси в 2D экране
                    double axisDotX = axisDir.x();
                    double axisDotY = axisDir.y();
                    double axisDotZ = axisDir.z();
                    
                    // Нормализуем длину вектора для проецирования
                    double axisLength2D = std::sqrt(axisDotX * axisDotX + axisDotY * axisDotY);
                    
                    // Проекция движения мыши на направление оси
                    double dotProduct = (delta.x() * axisDotX + delta.y() * axisDotY);
                    double movement = dotProduct / (axisLength2D > 0 ? axisLength2D : 1.0);
                    
                    // Применяем движение вдоль каждой компоненты оси
                    double dx = movement * axisDotX;
                    double dy = movement * axisDotY;
                    double dz = movement * axisDotZ;
                    
                    // Применяем движение только вдоль выбранной оси
                    for (auto* o : m_selectedObjects) {
                        if (o) {
                            o->translate(dx, dy);
                            // Z координата пока применяется через translate, 
                            // но в будущем можно добавить translate3D
                        }
                    }
                    
                    if (!m_selectedObjects.isEmpty()) {
                        // Если это манипулятор конца линии, перемещаем соответствующую точку
                        if (m_activeGizmo == m_startGizmo || m_activeGizmo == m_endGizmo) {
                            auto* line = dynamic_cast<LineObject*>(m_selectedObjects.first());
                            if (line) {
                                // Применяем движение к соответствующему концу линии
                                if (m_activeGizmo == m_startGizmo) {
                                    QPointF newPos = line->getStartScenePos() + QPointF(dx, dy);
                                    QPointF localPos = line->mapFromScene(newPos);
                                    line->setStart(localPos);
                                    m_startGizmo->setTargetPosition(line->getStartScenePos());
                                } else {
                                    QPointF newPos = line->getEndScenePos() + QPointF(dx, dy);
                                    QPointF localPos = line->mapFromScene(newPos);
                                    line->setEnd(localPos);
                                    m_endGizmo->setTargetPosition(line->getEndScenePos());
                                }
                            }
                        } else {
                            m_gizmo->updatePosition();
                        }
                        emit objectModified(m_selectedObjects.first());
                    }
                } else if (m_activeAxis == -1 && !m_selectedObjects.isEmpty()) {
                    // Движение в плоскости линии
                    auto* line = dynamic_cast<LineObject*>(m_selectedObjects.first());
                    if (line) {
                        // Получаем направление линии
                        QPointF p1 = line->getStartPoint();
                        QPointF p2 = line->getEndPoint();
                        QPointF lineDir = p2 - p1;
                        double lineLength = std::sqrt(lineDir.x() * lineDir.x() + lineDir.y() * lineDir.y());
                        
                        if (lineLength > 0.01) {
                            lineDir = lineDir / lineLength;
                            
                            // Проецируем движение мыши на направление линии
                            QPointF delta = scenePos - m_lastMousePos;
                            double dotProduct = delta.x() * lineDir.x() + delta.y() * lineDir.y();
                            QPointF projectedDelta = lineDir * dotProduct;
                            
                            // Двигаем линию вдоль своего направления
                            line->translate(projectedDelta.x(), projectedDelta.y());
                            
                            // Обновляем позиции манипуляторов концов
                            m_startGizmo->setTargetPosition(line->getStartScenePos());
                            m_endGizmo->setTargetPosition(line->getEndScenePos());
                            
                            emit objectModified(line);
                        }
                    }
                }
                
                m_lastMousePos = scenePos;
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
            
        case InteractionMode::Move:
        case InteractionMode::Rotate:
        case InteractionMode::Scale:
        case InteractionMode::Mirror:
            handleTransformModeMove(scenePos);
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
            
        case InteractionMode::Move:
        case InteractionMode::Rotate:
        case InteractionMode::Scale:
        case InteractionMode::Mirror:
            handleTransformModeRelease(scenePos, modifiers);
            break;
    }
    
    // Сбрасываем состояние редактирования/перетаскивания
    m_isEditing = false;
    m_editingHandleIndex = -1;
    m_isDraggingSelection = false;
    m_isDraggingAxis = false;
    m_activeAxis = -1;
    m_activeGizmo = nullptr;
    // НЕ сбрасываем m_clickCounter здесь, чтобы сохранять счетчик между кликами
    
    if (m_gizmo) {
        m_gizmo->setActiveAxis(-1);
    }
    if (m_startGizmo) {
        m_startGizmo->setActiveAxis(-1);
    }
    if (m_endGizmo) {
        m_endGizmo->setActiveAxis(-1);
    }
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
        
        // Обновляем манипулятор
        updateGizmo();
        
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
    
    // Обновляем манипулятор
    updateGizmo();
    
    emit objectSelected(m_selectedObject);
    updateStatusBar();
}

void InteractionManager::clearSelection()
{
    for (auto* o : m_selectedObjects) {
        if (o) o->setHighlighted(false);
    }
    m_selectedObjects.clear();
    
    // Скрываем манипуляторы
    if (m_gizmo) {
        m_gizmo->setVisible(false);
    }
    if (m_startGizmo) {
        m_startGizmo->setVisible(false);
    }
    if (m_endGizmo) {
        m_endGizmo->setVisible(false);
    }
    
    selectObject(nullptr);
}

void InteractionManager::startCreatingPoint(const QPointF& position)
{
    qDebug() << "startCreatingPoint scenePos=" << position;
    
    m_creatingObject = new PointObject(position);
    m_scene->addItem(m_creatingObject);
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
    
    // Убеждаемся, что объект остается выделенным после редактирования ручки
    if (m_selectedObject) {
        m_selectedObject->setHighlighted(true);
        m_selectedObjects = { m_selectedObject };
    }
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

void InteractionManager::updateGizmo()
{
    // Гизмо отключено
    Q_UNUSED(m_selectedObject);
}

void InteractionManager::showEndpointGizmo(bool start, bool visible)
{
    Q_UNUSED(start);
    Q_UNUSED(visible);
}

void InteractionManager::hideEndpointGizmos()
{
    if (m_startGizmo) m_startGizmo->setVisible(false);
    if (m_endGizmo) m_endGizmo->setVisible(false);
    // Показываем главный манипулятор обратно
    if (m_gizmo && m_selectedObject) {
        m_gizmo->setVisible(true);
    }
}

bool InteractionManager::isInGizmoProtectedArea(const QPointF& scenePos) const
{
    Q_UNUSED(scenePos);
    return false;
}

void InteractionManager::handleKeyPress(Qt::Key key)
{
    switch (key) {
        case Qt::Key_X:
            m_constraintAxis = 0; // Ограничение по оси X
            break;
        case Qt::Key_Y:
            m_constraintAxis = 1; // Ограничение по оси Y
            break;
        case Qt::Key_Z:
            m_constraintAxis = 2; // Ограничение по оси Z
            break;
        default:
            break;
    }
}

void InteractionManager::handleKeyRelease(Qt::Key key)
{
    switch (key) {
        case Qt::Key_X:
        case Qt::Key_Y:
        case Qt::Key_Z:
            m_constraintAxis = -1; // Снимаем ограничение
            break;
        default:
            break;
    }
}

// Реализация обработчиков для разных режимов

void InteractionManager::handleSelectModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers)
{
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    
    // Инициализируем время первого клика если это первый клик
    if (m_lastClickTime == 0) {
        m_lastClickTime = currentTime;
    }
    
    // Проверяем, нужно ли сбросить счетчик (слишком давно прошло или новый клик далеко)
    if ((currentTime - m_lastClickTime) > 500 || 
        QLineF(scenePos, m_lastClickPos).length() > 50) {
        m_clickCounter = 0;
    }
    m_lastClickTime = currentTime;
    m_lastClickPos = scenePos;
    
    // СНАЧАЛА проверяем мини-манипуляторы (они имеют приоритет)
    if (m_startGizmo && m_startGizmo->isVisible()) {
        if (m_startGizmo->containsPoint(scenePos)) {
            int axis = m_startGizmo->getAxisAt(scenePos);
            if (axis >= 0) {
                m_isDraggingAxis = true;
                m_activeAxis = axis;
                m_startGizmo->setActiveAxis(axis);
                m_activeGizmo = m_startGizmo;
                m_clickCounter = 0; // Сбрасываем счетчик при клике на триногу
                return;
            }
        }
    }
    
    if (m_endGizmo && m_endGizmo->isVisible()) {
        if (m_endGizmo->containsPoint(scenePos)) {
            int axis = m_endGizmo->getAxisAt(scenePos);
            if (axis >= 0) {
                m_isDraggingAxis = true;
                m_activeAxis = axis;
                m_endGizmo->setActiveAxis(axis);
                m_activeGizmo = m_endGizmo;
                m_clickCounter = 0; // Сбрасываем счетчик при клике на триногу
                return;
            }
        }
    }
    
    // Проверяем попадание в главный манипулятор
    if (m_gizmo && m_gizmo->isVisible() && m_gizmo->containsPoint(scenePos)) {
        int axis = m_gizmo->getAxisAt(scenePos);
        if (axis >= 0) {
            m_isDraggingAxis = true;
            m_activeAxis = axis;
            m_gizmo->setActiveAxis(axis);
            m_activeGizmo = m_gizmo;
            m_clickCounter = 0; // Сбрасываем счетчик при клике на триногу
            return;
        }
    }
    
    // Проверяем, не попали ли в защищенную область манипуляторов
    if (isInGizmoProtectedArea(scenePos)) {
        // Если попали в защищенную область, но НЕ в саму триногу - ничего не делаем
        // это предотвратит клик на объект под триногой
        m_clickCounter = 0; // Сбрасываем счетчик
        return;
    }
    
    GraphicObject* obj = findObjectAt(scenePos);
    if (obj) {
        // Проверяем, попали ли в концы линии для активации мини-манипуляторов
        if (auto* line = dynamic_cast<LineObject*>(obj)) {
            // Проверяем, близко ли мы к концам линии
            QPointF startPos = line->getStartScenePos();
            QPointF endPos = line->getEndScenePos();
            double distToStart = QLineF(scenePos, startPos).length();
            double distToEnd = QLineF(scenePos, endPos).length();
            
            if (distToStart < 30.0 || distToEnd < 30.0) {
                // Клик близко к концу - показываем мини-манипулятор
                if (distToStart < distToEnd) {
                    showEndpointGizmo(true, true);
                } else {
                    showEndpointGizmo(false, true);
                }
                // Не меняем выделение, если объект уже выделен
                if (m_selectedObject != obj) {
                    selectObject(obj);
                    m_selectedObjects = { obj };
                }
                return;
            }
            
            // Если линия уже выделена и показывается мини-манипулятор
            if (m_selectedObject == obj && (m_startGizmo->isVisible() || m_endGizmo->isVisible())) {
                // Увеличиваем счетчик кликов
                m_clickCounter++;
                
                // Нужно 2 клика чтобы переключиться на обычное выделение
                if (m_clickCounter >= 2) {
                    // Переключаемся на обычное выделение
                    hideEndpointGizmos();
                    m_clickCounter = 0;
                    // Не делаем return, продолжаем с обычной логикой
                } else {
                    // Кликнули на саму линию, но мини-манипулятор уже показан - ничего не делаем
                    // Просто начинаем перетаскивание
                    m_isDraggingSelection = true;
                    return;
                }
            }
            
            // Для линии: если кликнули на саму линию, ограничиваем движение плоскостью линии
            m_isDraggingAxis = true;
            m_activeAxis = -1; // Специальное значение для движения в плоскости
        }
        
        // Проверяем, есть ли уже мини-манипуляторы на этой линии
        bool isLineWithMinis = (dynamic_cast<LineObject*>(obj) && 
                                m_startGizmo && m_startGizmo->isVisible() || 
                                m_endGizmo && m_endGizmo->isVisible());
        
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
            // Скрываем мини-манипуляторы ТОЛЬКО если выбираем ДРУГОЙ объект
            if (m_selectedObject != obj && !isLineWithMinis) {
                if (m_startGizmo) m_startGizmo->setVisible(false);
                if (m_endGizmo) m_endGizmo->setVisible(false);
                selectObject(obj);
                m_selectedObjects = { obj };
            }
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
            // Если были показаны мини-манипуляторы и кликнули мимо - убираем их
            if ((m_startGizmo && m_startGizmo->isVisible()) || 
                (m_endGizmo && m_endGizmo->isVisible())) {
                hideEndpointGizmos();
            }
            clearSelection();
        }
    }
}

void InteractionManager::handleCreateModePress(const QPointF& scenePos)
{
    if (!m_creatingObject) {
        QPointF correctedPos = scenePos;
        correctedPos.rx() += 150;
        
        switch (m_createObjectType) {
            case CreateObjectType::Point:
                startCreatingPoint(correctedPos);
                break;
            case CreateObjectType::Line:
                startCreatingLine(correctedPos);
                break;
        }
    }
}

void InteractionManager::handleCreateModeMove(const QPointF& scenePos)
{
    if (m_creatingObject) {
        if (m_createObjectType == CreateObjectType::Line) {
            updateCreatingLine(scenePos);
        }
        // Для точки ничего не делаем при движении
    }
}

void InteractionManager::handleCreateModeRelease(const QPointF& scenePos)
{
    if (m_creatingObject) {
        if (m_createObjectType == CreateObjectType::Line) {
            finishCreatingLine(scenePos);
        } else if (m_createObjectType == CreateObjectType::Point) {
            // Для точки завершаем создание сразу
            PointObject* point = static_cast<PointObject*>(m_creatingObject);
            emit objectCreated(point);
            selectObject(point);
            emit objectModified(point);
            m_creatingObject = nullptr;
        }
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
            // Убеждаемся, что объект выделен перед началом редактирования ручки
            obj->setHighlighted(true);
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

// Реализация обработчиков для режимов трансформации

void InteractionManager::handleTransformModePress(const QPointF& scenePos, Qt::KeyboardModifiers modifiers)
{
    GraphicObject* obj = findObjectAt(scenePos);
    if (obj) {
        selectObject(obj);
        m_selectedObjects = { obj };
        m_isDraggingSelection = true;
        
        // Для режима зеркалирования применяем трансформацию сразу
        if (m_currentMode == InteractionMode::Mirror) {
            applyMirrorTransform(obj);
        }
    }
}

void InteractionManager::handleTransformModeMove(const QPointF& scenePos)
{
    if (m_isDraggingSelection && !m_selectedObjects.isEmpty()) {
        QPointF delta = scenePos - m_lastMousePos;
        
        switch (m_currentMode) {
            case InteractionMode::Move:
                // Простое перемещение
                for (auto* obj : m_selectedObjects) {
                    if (obj) obj->translate(delta.x(), delta.y());
                }
                break;
                
            case InteractionMode::Rotate:
                // Вращение вокруг центра объекта
                if (m_selectedObject) {
                    QPointF center = m_selectedObject->pos();
                    QPointF toMouse = scenePos - center;
                    QPointF toLastMouse = m_lastMousePos - center;
                    
                    double angle1 = atan2(toLastMouse.y(), toLastMouse.x());
                    double angle2 = atan2(toMouse.y(), toMouse.x());
                    double deltaAngle = (angle2 - angle1) * 180.0 / M_PI;
                    
                    m_selectedObject->rotate(deltaAngle);
                }
                break;
                
            case InteractionMode::Scale:
                // Масштабирование относительно центра объекта
                if (m_selectedObject) {
                    QPointF center = m_selectedObject->pos();
                    double distToCenter = QLineF(center, scenePos).length();
                    double lastDistToCenter = QLineF(center, m_lastMousePos).length();
                    
                    if (lastDistToCenter > 0) {
                        double scaleFactor = distToCenter / lastDistToCenter;
                        m_selectedObject->scale(scaleFactor, scaleFactor);
                    }
                }
                break;
                
            case InteractionMode::Mirror:
                // Зеркалирование уже применено в handleTransformModePress
                break;
                
            default:
                break;
        }
        
        if (!m_selectedObjects.isEmpty()) {
            emit objectModified(m_selectedObjects.first());
        }
        m_lastMousePos = scenePos;
    }
}

void InteractionManager::handleTransformModeRelease(const QPointF& scenePos, Qt::KeyboardModifiers modifiers)
{
    Q_UNUSED(scenePos);
    Q_UNUSED(modifiers);
    
    // Сбрасываем состояние перетаскивания
    m_isDraggingSelection = false;
}

void InteractionManager::applyMirrorTransform(GraphicObject* obj)
{
    if (!obj) return;
    
    // Простое зеркалирование по оси Y (горизонтальное отражение)
    obj->scale(1.0, -1.0);
    emit objectModified(obj);
}
