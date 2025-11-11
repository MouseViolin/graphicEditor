#include "MainWindow.h"
#include "../graphics/LineObject.h"
#include "../graphics/PointObject.h"
#include "../graphics/GroupObject.h"
#include <QApplication>
#include <QMenuBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QTreeWidgetItem>
#include <QDebug>
#include <QPainter>
#include <QPen>
#include <QLineEdit>
#include <QContextMenuEvent>
#include <QInputDialog>
#include "RotateDialog.h"
#include "ScaleDialog.h"
#include "MirrorDialog.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_showGrid(false)
    , m_trimetricWindow(nullptr)
{
    setupUI();
    setupGroupActions();
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    setupObjectTree();
    setupGraphicsView();
    
    // Создаем менеджер взаимодействия
    m_interactionManager = new InteractionManager(m_graphicsScene, this);
    
    // Подключаем сигналы
    connect(m_interactionManager, &InteractionManager::objectSelected,
            this, &MainWindow::onObjectSelected);
    connect(m_interactionManager, &InteractionManager::objectCreated,
            this, &MainWindow::onObjectCreated);
    connect(m_interactionManager, &InteractionManager::objectDeleted,
            this, &MainWindow::onObjectDeleted);
    connect(m_interactionManager, &InteractionManager::objectModified,
            this, &MainWindow::onObjectModified);
    connect(m_interactionManager, &InteractionManager::statusChanged,
            this, &MainWindow::onStatusChanged);
    
    // Отключаем взаимодействие через холст: создаем/редактируем только через UI
    
    // Устанавливаем начальный режим
    m_interactionManager->setMode(InteractionMode::Select);
    updateToolButtons();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    setWindowTitle("Graphic Editor");
    setMinimumSize(800, 600);
    resize(1200, 800);
    
    // Создаем центральный виджет
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    // Создаем основной layout
    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);
    
    // Создаем левую панель с инструментами
    QWidget* leftPanel = new QWidget();
    leftPanel->setFixedWidth(150);
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    
    // Создаем кнопки инструментов
    m_selectButton = new QPushButton("Select");
    m_createPointButton = new QPushButton("Create Point");
    m_createLineButton = new QPushButton("Create Line");
    m_createCubeButton = new QPushButton("Create Cube");
    m_deleteButton = new QPushButton("Delete");
    m_gridButton = new QPushButton("Show Grid");
    
    // Создаем кнопки трансформаций
    m_moveButton = new QPushButton("Move");
    m_rotateButton = new QPushButton("Rotate");
    m_scaleButton = new QPushButton("Scale");
    m_mirrorButton = new QPushButton("Mirror");
    m_trimetricGroupButton = new QPushButton("Trimetric (Group)");
    
    // Подключаем кнопки
    connect(m_selectButton, &QPushButton::clicked, this, &MainWindow::onSelectMode);
    connect(m_createPointButton, &QPushButton::clicked, this, &MainWindow::onCreatePointMode);
    connect(m_createLineButton, &QPushButton::clicked, this, &MainWindow::onCreateLineMode);
    connect(m_createCubeButton, &QPushButton::clicked, this, &MainWindow::onCreateCube);
    connect(m_deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteMode);
    connect(m_gridButton, &QPushButton::clicked, this, &MainWindow::onToggleGrid);
    
    connect(m_moveButton, &QPushButton::clicked, this, &MainWindow::onMoveMode);
    connect(m_rotateButton, &QPushButton::clicked, this, &MainWindow::onRotateMode);
    connect(m_scaleButton, &QPushButton::clicked, this, &MainWindow::onScaleMode);
    connect(m_mirrorButton, &QPushButton::clicked, this, &MainWindow::onMirrorMode);
    connect(m_trimetricGroupButton, &QPushButton::clicked, this, &MainWindow::onShowTrimetricForGroup);
    
    // Добавляем кнопки в layout
    leftLayout->addWidget(m_selectButton);
    leftLayout->addWidget(m_createPointButton);
    leftLayout->addWidget(m_createLineButton);
    leftLayout->addWidget(m_createCubeButton);
    // Edit button removed
    leftLayout->addWidget(m_deleteButton);
    leftLayout->addWidget(m_gridButton);
    
    // Добавляем разделитель
    QFrame* separator = new QFrame();
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    leftLayout->addWidget(separator);
    
    // Добавляем кнопки трансформаций
    leftLayout->addWidget(new QLabel("Transformations:"));
    leftLayout->addWidget(m_moveButton);
    leftLayout->addWidget(m_rotateButton);
    leftLayout->addWidget(m_scaleButton);
    leftLayout->addWidget(m_mirrorButton);
    leftLayout->addWidget(m_trimetricGroupButton);
    leftLayout->addStretch();
    
    // Создаем область рисования
    m_graphicsScene = new CustomGraphicsScene(this);
    m_graphicsView = new CustomGraphicsView();
    m_graphicsView->setScene(m_graphicsScene);
    m_graphicsView->centerOn(0,0);
    m_graphicsView->scale(1, -1);
    m_graphicsView->setRenderHint(QPainter::Antialiasing);
    m_graphicsView->setBackgroundBrush(Qt::white);
    
    // Создаем дерево объектов
    m_objectTree = new QTreeWidget();
    m_objectTree->setHeaderLabel("Objects");
    m_objectTree->setMaximumWidth(200);
    
    connect(m_objectTree, &QTreeWidget::itemClicked,
            this, &MainWindow::onTreeItemClicked);
    // Delete key on tree removes selected object(s)
    m_objectTree->installEventFilter(this);
    
    // Добавляем компоненты в основной layout
    mainLayout->addWidget(leftPanel);
    mainLayout->addWidget(m_graphicsView, 1);
    mainLayout->addWidget(m_objectTree);
}

void MainWindow::setupMenuBar()
{
    QMenuBar* menuBar = this->menuBar();
    
    // Меню File
    QMenu* fileMenu = menuBar->addMenu("File");
    QAction* newAction = fileMenu->addAction("New");
    QAction* openAction = fileMenu->addAction("Open");
    QAction* saveAction = fileMenu->addAction("Save");
    fileMenu->addSeparator();
    QAction* exitAction = fileMenu->addAction("Exit");
    
    // Меню Edit
    QMenu* editMenu = menuBar->addMenu("Edit");
    QAction* undoAction = editMenu->addAction("Undo");
    QAction* redoAction = editMenu->addAction("Redo");
    editMenu->addSeparator();
    editMenu->addAction(m_groupAction);
    editMenu->addAction(m_ungroupAction);
    
    // Меню View
    QMenu* viewMenu = menuBar->addMenu("View");
    QAction* zoomInAction = viewMenu->addAction("Zoom In");
    QAction* zoomOutAction = viewMenu->addAction("Zoom Out");
    QAction* fitToWindowAction = viewMenu->addAction("Fit to Window");
    viewMenu->addSeparator();
    viewMenu->addAction(m_trimetricAction);
}

void MainWindow::setupGroupActions()
{
    m_groupAction = new QAction("Group", this);
    m_groupAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
    connect(m_groupAction, &QAction::triggered, this, &MainWindow::onGroupSelected);

    m_ungroupAction = new QAction("Ungroup", this);
    m_ungroupAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_G));
    connect(m_ungroupAction, &QAction::triggered, this, &MainWindow::onUngroupSelected);

    m_trimetricAction = new QAction("Show Trimetric Projection", this);
    m_trimetricAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    connect(m_trimetricAction, &QAction::triggered, this, &MainWindow::onShowTrimetricProjection);

    addAction(m_groupAction);
    addAction(m_ungroupAction);
    addAction(m_trimetricAction);
}

void MainWindow::setupToolBar()
{
    // Панель инструментов будет создана в setupUI
}

void MainWindow::setupStatusBar()
{
    m_statusBar = this->statusBar();
    m_statusLabel = new QLabel("Ready");
    m_statusBar->addWidget(m_statusLabel);

    // Поля для формулы
    m_equationEdit = new QLineEdit();
    m_equationEdit->setPlaceholderText("Ax+By+C=0");
    m_equationEdit->setVisible(false);
    m_statusBar->addPermanentWidget(m_equationEdit, 1);

    // Поля для координат объекта (3D)
    m_xEdit = new QLineEdit(); m_xEdit->setFixedWidth(60);
    m_yEdit = new QLineEdit(); m_yEdit->setFixedWidth(60);
    m_zEdit = new QLineEdit(); m_zEdit->setFixedWidth(60);
    
    m_statusBar->addPermanentWidget(new QLabel("X=")); m_statusBar->addPermanentWidget(m_xEdit);
    m_statusBar->addPermanentWidget(new QLabel("Y=")); m_statusBar->addPermanentWidget(m_yEdit);
    m_statusBar->addPermanentWidget(new QLabel("Z=")); m_statusBar->addPermanentWidget(m_zEdit);
    
    m_xEdit->setVisible(false); m_yEdit->setVisible(false); m_zEdit->setVisible(false);

    // Поля для точек линии (2D -> 3D)
    m_x1Edit = new QLineEdit(); m_x1Edit->setFixedWidth(50);
    m_y1Edit = new QLineEdit(); m_y1Edit->setFixedWidth(50);
    m_z1Edit = new QLineEdit(); m_z1Edit->setFixedWidth(50);
    m_x2Edit = new QLineEdit(); m_x2Edit->setFixedWidth(50);
    m_y2Edit = new QLineEdit(); m_y2Edit->setFixedWidth(50);
    m_z2Edit = new QLineEdit(); m_z2Edit->setFixedWidth(50);

    m_statusBar->addPermanentWidget(new QLabel("x1=")); m_statusBar->addPermanentWidget(m_x1Edit);
    m_statusBar->addPermanentWidget(new QLabel("y1=")); m_statusBar->addPermanentWidget(m_y1Edit);
    m_statusBar->addPermanentWidget(new QLabel("z1=")); m_statusBar->addPermanentWidget(m_z1Edit);
    m_statusBar->addPermanentWidget(new QLabel("x2=")); m_statusBar->addPermanentWidget(m_x2Edit);
    m_statusBar->addPermanentWidget(new QLabel("y2=")); m_statusBar->addPermanentWidget(m_y2Edit);
    m_statusBar->addPermanentWidget(new QLabel("z2=")); m_statusBar->addPermanentWidget(m_z2Edit);

    m_x1Edit->setVisible(false); m_y1Edit->setVisible(false); m_z1Edit->setVisible(false);
    m_x2Edit->setVisible(false); m_y2Edit->setVisible(false); m_z2Edit->setVisible(false);

    // Сигналы для изменения координат
    connect(m_xEdit, &QLineEdit::editingFinished, this, &MainWindow::onObjectCoordinatesEdited);
    connect(m_yEdit, &QLineEdit::editingFinished, this, &MainWindow::onObjectCoordinatesEdited);
    connect(m_zEdit, &QLineEdit::editingFinished, this, &MainWindow::onObjectCoordinatesEdited);
    
    connect(m_x1Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_y1Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_z1Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_x2Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_y2Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_z2Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_equationEdit, &QLineEdit::editingFinished, this, &MainWindow::onEquationEdited);
}

void MainWindow::onEquationEdited()
{
    if (!m_interactionManager) return;

    GraphicObject* selected = m_interactionManager->getSelectedObject();
    if (auto* line = dynamic_cast<LineObject*>(selected)) {
        QString text = m_equationEdit->text().remove(' '); 

        QRegularExpression re(R"(^([+-]?\d+(\.\d+)?)x([+-]?\d+(\.\d+)?)y([+-]?\d+(\.\d+)?)=0$)");
        auto m = re.match(text);

        if (m.hasMatch()) {
            LineObject::LineEquation eq;
            eq.A = m.captured(1).toDouble();
            eq.B = m.captured(3).toDouble();
            eq.C = m.captured(5).toDouble();

            line->setEquation(eq);
            m_graphicsScene->update();
            m_statusLabel->setText("Line updated");
        } else {
            m_statusLabel->setText("Invalid equation format");
        }
    }
}

void MainWindow::setupObjectTree()
{
    // Дерево объектов уже создано в setupUI
}

void MainWindow::setupGraphicsView()
{
    // Настройка области рисования
    m_graphicsScene->setSceneRect(-100, -100, 200, 200);
    m_graphicsView->setScene(m_graphicsScene);
    m_graphicsView->setDragMode(QGraphicsView::NoDrag);
    
    // Устанавливаем флаги для правильной обработки событий мыши
    m_graphicsView->setMouseTracking(true);
    m_graphicsView->setFocusPolicy(Qt::StrongFocus);
}

void MainWindow::updateToolButtons()
{
    // Сбрасываем стили всех кнопок
    m_selectButton->setStyleSheet("");
    m_createPointButton->setStyleSheet("");
    m_createLineButton->setStyleSheet("");
    // edit button removed
    m_deleteButton->setStyleSheet("");
    m_moveButton->setStyleSheet("");
    m_rotateButton->setStyleSheet("");
    m_scaleButton->setStyleSheet("");
    m_mirrorButton->setStyleSheet("");
    
    // Подсвечиваем активную кнопку
    switch (m_interactionManager->getMode()) {
        case InteractionMode::Select:
            m_selectButton->setStyleSheet("background-color: lightblue;");
            break;
        case InteractionMode::Create:
            if (m_interactionManager->getCreateObjectType() == CreateObjectType::Point) {
                m_createPointButton->setStyleSheet("background-color: lightgreen;");
            } else {
                m_createLineButton->setStyleSheet("background-color: lightgreen;");
            }
            break;
        case InteractionMode::Delete:
            m_deleteButton->setStyleSheet("background-color: lightcoral;");
            break;
        case InteractionMode::Move:
            break;
        case InteractionMode::Rotate:
            m_rotateButton->setStyleSheet("background-color: lightpink;");
            break;
        case InteractionMode::Scale:
            m_scaleButton->setStyleSheet("background-color: lightgray;");
            break;
        case InteractionMode::Mirror:
            m_mirrorButton->setStyleSheet("background-color: lightsteelblue;");
            break;
    }
    
    // Обновляем кнопку сетки
    m_gridButton->setStyleSheet(m_showGrid ? "background-color: lightgreen;" : "");
}

void MainWindow::updateObjectTree()
{
    m_objectTree->clear();

    std::function<void(GraphicObject*, QTreeWidgetItem*)> addToTree = [&](GraphicObject* obj, QTreeWidgetItem* parent){
        if (!obj) return;
        QTreeWidgetItem* node = new QTreeWidgetItem();
        node->setText(0, obj->getObjectInfo());
        node->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<void*>(obj)));
        if (parent) parent->addChild(node); else m_objectTree->addTopLevelItem(node);
        if (auto* group = dynamic_cast<GroupObject*>(obj)) {
            for (auto* child : group->getObjects()) {
                addToTree(child, node);
            }
        }
    };

    // Добавляем только верхнеуровневые: пропускаем объекты, уже входящие в группу
    for (QGraphicsItem* item : m_graphicsScene->items()) {
        if (auto* obj = dynamic_cast<GraphicObject*>(item)) {
            // Показываем только те, у кого нет родительской группы
            if (obj->isGrouped()) continue;
            addToTree(obj, nullptr);
        }
    }
}

void MainWindow::updateStatusBar()
{
    GraphicObject* selected = m_interactionManager->getSelectedObject();
    if (!selected) {
        m_statusLabel->setText("Ready");
        m_equationEdit->setVisible(false);
        m_xEdit->setVisible(false);
        m_yEdit->setVisible(false);
        m_zEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_z1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
        m_z2Edit->setVisible(false);
        return;
    }

    if (auto* line = dynamic_cast<LineObject*>(selected)) {
        m_equationEdit->setText(line->equationToString3D());
        m_equationEdit->setVisible(true);

        m_x1Edit->setText(QString::number(line->getStartPoint().x()));
        m_y1Edit->setText(QString::number(line->getStartPoint().y()));
        m_z1Edit->setText("0"); // Default z coordinate
        m_x2Edit->setText(QString::number(line->getEndPoint().x()));
        m_y2Edit->setText(QString::number(line->getEndPoint().y()));
        m_z2Edit->setText("0"); // Default z coordinate

        m_x1Edit->setVisible(true);
        m_y1Edit->setVisible(true);
        m_z1Edit->setVisible(true);
        m_x2Edit->setVisible(true);
        m_y2Edit->setVisible(true);
        m_z2Edit->setVisible(true);
        
        // Скрываем общие поля координат для линии
        m_xEdit->setVisible(false);
        m_yEdit->setVisible(false);
        m_zEdit->setVisible(false);

        m_statusLabel->setText("Selected line");
    } else if (auto* point = dynamic_cast<PointObject*>(selected)) {
        // Для точки показываем общие поля координат
        Point3D pos = point->getPosition3D();
        m_xEdit->setText(QString::number(pos.x()));
        m_yEdit->setText(QString::number(pos.y()));
        m_zEdit->setText(QString::number(pos.z()));
        
        m_xEdit->setVisible(true);
        m_yEdit->setVisible(true);
        m_zEdit->setVisible(true);
        
        // Скрываем поля для линии
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_z1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
        m_z2Edit->setVisible(false);
        
        m_statusLabel->setText(QString("Point (%1, %2, %3)").arg(pos.x()).arg(pos.y()).arg(pos.z()));
    } else {
        // Для других объектов (группы и т.д.)
        QPointF p = selected->pos();
        m_xEdit->setText(QString::number(p.x()));
        m_yEdit->setText(QString::number(p.y()));
        m_zEdit->setText("0"); // Default z coordinate
        
        m_xEdit->setVisible(true);
        m_yEdit->setVisible(true);
        m_zEdit->setVisible(true);
        
        // Скрываем поля для линии
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_z1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
        m_z2Edit->setVisible(false);
        
        m_statusLabel->setText(QString("Object (%1, %2, 0)").arg(p.x()).arg(p.y()));
    }
}

QPointF MainWindow::getScenePosition(QMouseEvent* event) const
{
    return m_graphicsView->mapToScene(event->pos());
}

QPointF MainWindow::getCorrectScenePos(QMouseEvent* event, InteractionMode mode) const
{
    if (mode == InteractionMode::Create) {
        // Для создания линии просто mapToScene(event->pos())
        return m_graphicsView->mapToScene(event->pos());
    } else {
        // Для всего остального компенсируем левую панель
        QPoint viewPos = m_graphicsView->mapFrom(this, event->pos());
        return m_graphicsView->mapToScene(viewPos);
    }
}

void MainWindow::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        QPointF scenePos = getCorrectScenePos(event, m_interactionManager->getMode());
        m_interactionManager->handleMousePress(scenePos, event->button(), event->modifiers());
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* event)
{
    QPointF scenePos = m_graphicsView->mapToScene(event->pos());
    m_interactionManager->handleMouseMove(scenePos);
}

void MainWindow::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        QPointF scenePos = m_graphicsView->mapToScene(event->pos());
        m_interactionManager->handleMouseRelease(scenePos, event->button(), event->modifiers());
    }
}

void MainWindow::contextMenuEvent(QContextMenuEvent* event)
{
    QMenu menu(this);
    menu.addAction(m_groupAction);
    menu.addAction(m_ungroupAction);
    menu.exec(event->globalPos());
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Delete) {
        // Глобальное удаление для выделенных объектов
        auto list = m_interactionManager->getSelectedObjects();
        if (!list.isEmpty()) {
            for (auto* obj : list) {
                if (!obj) continue;
                m_graphicsScene->removeItem(obj);
                delete obj;
            }
            m_interactionManager->clearSelection();
            updateObjectTree();
            m_graphicsScene->update();
            return; // не отдаём дальше
        }
    }
    if (m_interactionManager) {
        m_interactionManager->handleKeyPress(static_cast<Qt::Key>(event->key()));
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (m_interactionManager) {
        m_interactionManager->handleKeyRelease(static_cast<Qt::Key>(event->key()));
    }
    QMainWindow::keyReleaseEvent(event);
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_objectTree && event->type() == QEvent::KeyPress) {
        auto* ke = static_cast<QKeyEvent*>(event);
        if (ke->key() == Qt::Key_Delete) {
            QList<QTreeWidgetItem*> items = m_objectTree->selectedItems();
            for (auto* it : items) {
                void* ptr = it->data(0, Qt::UserRole).value<void*>();
                if (!ptr) continue;
                auto* obj = static_cast<GraphicObject*>(ptr);
                if (obj) {
                    m_graphicsScene->removeItem(obj);
                    emit m_interactionManager->objectDeleted(obj);
                    delete obj;
                }
            }
            m_interactionManager->clearSelection();
            updateObjectTree();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::onGroupSelected()
{
    auto selected = m_interactionManager->getSelectedObjects();
    QList<GraphicObject*> groupItems;
    for (auto* o : selected) {
        if (o) groupItems.append(o);
    }

    // Убираем объекты, которые уже входят в выбранные группы (чтобы не дублировать на одном уровне)
    auto containsDeep = [&](GroupObject* g, GraphicObject* obj, auto&& containsDeepRef) -> bool {
        if (!g || !obj) return false;
        for (auto* child : g->getObjects()) {
            if (child == obj) return true;
            if (auto* sub = dynamic_cast<GroupObject*>(child)) {
                if (containsDeepRef(sub, obj, containsDeepRef)) return true;
            }
        }
        return false;
    };

    QList<GraphicObject*> filtered;
    for (auto* o : groupItems) {
        bool skip = false;
        for (auto* maybeGroup : groupItems) {
            if (maybeGroup == o) continue;
            if (auto* g = dynamic_cast<GroupObject*>(maybeGroup)) {
                if (containsDeep(g, o, containsDeep)) { skip = true; break; }
            }
        }
        if (!skip) filtered.append(o);
    }

    groupItems = filtered;
    if (groupItems.size() >= 1) {
        // Create group as logical composite; children remain in scene
        auto* group = new GroupObject(groupItems);
        m_graphicsScene->addItem(group);
        m_interactionManager->selectObject(group);
        m_interactionManager->selectObjects({ group });
        updateObjectTree();
    }
}

void MainWindow::onUngroupSelected()
{
    auto* obj = m_interactionManager->getSelectedObject();
    auto* group = dynamic_cast<GroupObject*>(obj);
    if (!group) return;
    QList<GraphicObject*> children = group->ungroup();
    // Select children after ungroup
    m_interactionManager->selectObjects(children);
    updateObjectTree();
}

// Слоты для кнопок инструментов

void MainWindow::onSelectMode()
{
    m_interactionManager->setMode(InteractionMode::Select);
    updateToolButtons();
}

void MainWindow::onCreatePointMode()
{
    CreatePointDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        auto* point = new PointObject(Point3D(dlg.x(), dlg.y(), dlg.z()));
        m_graphicsScene->addItem(point);
        m_interactionManager->selectObject(point);
        onObjectCreated(point);
    }
}

void MainWindow::onCreateLineMode()
{
    CreateLineDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        auto* line = new LineObject(QPointF(dlg.x1(), dlg.y1()), QPointF(dlg.x2(), dlg.y2()));
        line->setStart3D(Point3D(dlg.x1(), dlg.y1(), dlg.z1()));
        line->setEnd3D(Point3D(dlg.x2(), dlg.y2(), dlg.z2()));
        m_graphicsScene->addItem(line);
        m_interactionManager->selectObject(line);
        onObjectCreated(line);
    }
}

void MainWindow::onCreateCube()
{
    const double s = 200.0;
    // Вершины куба (ось Z направлена «вверх»), угол в начале координат (0,0,0)
    struct V { double x,y,z; };
    V v[8] = {
        {0,   0,   0},   // 0
        {s,   0,   0},   // 1
        {s,   s,   0},   // 2
        {0,   s,   0},   // 3
        {0,   0,   s},   // 4
        {s,   0,   s},   // 5
        {s,   s,   s},   // 6
        {0,   s,   s}    // 7
    };
    // Рёбра (12)
    int e[12][2] = {
        {0,1},{1,2},{2,3},{3,0}, // нижнее основание
        {4,5},{5,6},{6,7},{7,4}, // верхнее основание
        {0,4},{1,5},{2,6},{3,7}  // вертикали
    };

    QList<GraphicObject*> lines;
    for (auto &edge : e) {
        V a = v[edge[0]]; V b = v[edge[1]];
        auto* ln = new LineObject(QPointF(a.x, a.y), QPointF(b.x, b.y));
        ln->setStart3D(Point3D(a.x, a.y, a.z));
        ln->setEnd3D(Point3D(b.x, b.y, b.z));
        m_graphicsScene->addItem(ln);
        lines.append(ln);
    }

    // Объединяем в группу
    auto* group = new GroupObject(lines);
    m_graphicsScene->addItem(group);
    m_interactionManager->selectObject(group);
    m_interactionManager->selectObjects({ group });
    updateObjectTree();
}

// Edit mode removed

void MainWindow::onDeleteMode()
{
    // Удаляем выделенные и возвращаемся в Select
    auto selected = m_interactionManager->getSelectedObjects();
    if (!selected.isEmpty()) {
        for (auto* obj : selected) {
            if (!obj) continue;
            m_graphicsScene->removeItem(obj);
            delete obj;
        }
        m_interactionManager->clearSelection();
        updateObjectTree();
        m_graphicsScene->update();
    }
    m_interactionManager->setMode(InteractionMode::Select);
    updateToolButtons();
}

void MainWindow::onToggleGrid()
{
    m_showGrid = !m_showGrid;
    m_graphicsScene->setShowGrid(m_showGrid);
    updateToolButtons();
}

// Слоты для трансформаций

void MainWindow::onMoveMode()
{
    // Диалог применения смещения
    QVector<GraphicObject*> selected;
    for (auto* o : m_interactionManager->getSelectedObjects()) if (o) selected.append(o);
    // Разворачиваем группы рекурсивно
    QVector<GraphicObject*> targets;
    std::function<void(GraphicObject*)> addObj = [&](GraphicObject* obj){
        if (auto* g = dynamic_cast<GroupObject*>(obj)) {
            for (auto* child : g->getObjects()) addObj(child);
        } else if (obj) {
            targets.append(obj);
        }
    };
    for (auto* o : selected) addObj(o);
    if (targets.isEmpty()) { m_statusLabel->setText("Select object(s) first"); return; }
    TransformSlidersDialog dlg(targets, this);
    if (dlg.exec() == QDialog::Accepted) {
        double dx = dlg.dx(), dy = dlg.dy(), dz = dlg.dz();
        for (auto* obj : targets) {
            if (auto* p = dynamic_cast<PointObject*>(obj)) {
                Point3D pos = p->getPosition3D();
                p->setPosition3D(Point3D(pos.x() + dx, pos.y() + dy, pos.z() + dz));
            } else if (auto* l = dynamic_cast<LineObject*>(obj)) {
                Point3D s = l->getStartPoint3D();
                Point3D e = l->getEndPoint3D();
                l->setStart3D(Point3D(s.x() + dx, s.y() + dy, s.z() + dz));
                l->setEnd3D(Point3D(e.x() + dx, e.y() + dy, e.z() + dz));
            } else {
                obj->translate(dx, dy);
            }
            obj->update();
        }
        // Обновляем границы групп, если они были выбраны
        for (auto* top : selected) {
            if (auto* g = dynamic_cast<GroupObject*>(top)) g->recalculateBounds();
        }
        updateObjectTree();
        m_graphicsScene->update();
    }
}

void MainWindow::onRotateMode()
{
    QVector<GraphicObject*> selected;
    for (auto* o : m_interactionManager->getSelectedObjects()) if (o) selected.append(o);
    QVector<GraphicObject*> targets;
    std::function<void(GraphicObject*)> addObj = [&](GraphicObject* obj){
        if (auto* g = dynamic_cast<GroupObject*>(obj)) {
            for (auto* child : g->getObjects()) addObj(child);
        } else if (obj) {
            targets.append(obj);
        }
    };
    for (auto* o : selected) addObj(o);
    if (targets.isEmpty()) { m_statusLabel->setText("Select object(s) first"); return; }
    RotateDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    double angle = dlg.angleDeg();
    char ax = dlg.axis();
    RotateDialog::Center cm = dlg.centerMode();

    auto rotateVec = [&](const QVector3D& p, const QVector3D& c) -> QVector3D {
        TransformMatrix t = TransformMatrix::translation(-c.x(), -c.y(), -c.z());
        TransformMatrix r;
        switch (ax) {
            case 'X': r = TransformMatrix::rotationX(angle); break;
            case 'Y': r = TransformMatrix::rotationY(angle); break;
            default:  r = TransformMatrix::rotationZ(angle); break;
        }
        TransformMatrix back = TransformMatrix::translation(c.x(), c.y(), c.z());
        TransformMatrix m = back * r * t;
        QVector3D res = m.transform(p);
        return res;
    };

    for (auto* obj : targets) {
        if (auto* p = dynamic_cast<PointObject*>(obj)) {
            Point3D P = p->getPosition3D();
            QVector3D center(0,0,0);
            if (cm == RotateDialog::Center::ObjectCenter) center = QVector3D(P.x(), P.y(), P.z());
            else if (cm == RotateDialog::Center::Custom) center = QVector3D(dlg.cx(), dlg.cy(), dlg.cz());
            QVector3D out = rotateVec(QVector3D(P.x(), P.y(), P.z()), center);
            p->setPosition3D(Point3D(out.x(), out.y(), out.z()));
            p->update();
        } else if (auto* l = dynamic_cast<LineObject*>(obj)) {
            Point3D S = l->getStartPoint3D();
            Point3D E = l->getEndPoint3D();
            QVector3D center(0,0,0);
            if (cm == RotateDialog::Center::ObjectCenter) {
                center = QVector3D((S.x()+E.x())/2.0, (S.y()+E.y())/2.0, (S.z()+E.z())/2.0);
            } else if (cm == RotateDialog::Center::Custom) {
                center = QVector3D(dlg.cx(), dlg.cy(), dlg.cz());
            }
            QVector3D s = rotateVec(QVector3D(S.x(), S.y(), S.z()), center);
            QVector3D e = rotateVec(QVector3D(E.x(), E.y(), E.z()), center);
            l->setStart3D(Point3D(s.x(), s.y(), s.z()));
            l->setEnd3D(Point3D(e.x(), e.y(), e.z()));
            l->update();
        } else {
            // Fallback: rotate around Z by moving points via translate/rotate if needed later
            obj->rotate(angle);
            obj->update();
        }
    }
    for (auto* top : selected) {
        if (auto* g = dynamic_cast<GroupObject*>(top)) g->recalculateBounds();
    }
    updateObjectTree();
    m_graphicsScene->update();
}

void MainWindow::onScaleMode()
{
    QVector<GraphicObject*> selected;
    for (auto* o : m_interactionManager->getSelectedObjects()) if (o) selected.append(o);
    QVector<GraphicObject*> targets;
    std::function<void(GraphicObject*)> addObj = [&](GraphicObject* obj){
        if (auto* g = dynamic_cast<GroupObject*>(obj)) {
            for (auto* child : g->getObjects()) addObj(child);
        } else if (obj) {
            targets.append(obj);
        }
    };
    for (auto* o : selected) addObj(o);
    if (targets.isEmpty()) { m_statusLabel->setText("Select object(s) first"); return; }
    ScaleDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    double sx = dlg.sx(), sy = dlg.sy(), sz = dlg.sz();
    auto cm = dlg.centerMode();
    auto scalePoint = [&](const QVector3D& p, const QVector3D& c) -> QVector3D {
        TransformMatrix t1 = TransformMatrix::translation(-c.x(), -c.y(), -c.z());
        TransformMatrix s = TransformMatrix::scaling(sx, sy, sz);
        TransformMatrix t2 = TransformMatrix::translation(c.x(), c.y(), c.z());
        return (t2 * s * t1).transform(p);
    };
    for (auto* obj : targets) {
        if (auto* p = dynamic_cast<PointObject*>(obj)) {
            Point3D P = p->getPosition3D();
            QVector3D center(0,0,0);
            if (cm == ScaleDialog::Center::ObjectCenter) center = QVector3D(P.x(), P.y(), P.z());
            else if (cm == ScaleDialog::Center::Custom) center = QVector3D(dlg.cx(), dlg.cy(), dlg.cz());
            QVector3D out = scalePoint(QVector3D(P.x(), P.y(), P.z()), center);
            p->setPosition3D(Point3D(out.x(), out.y(), out.z()));
            p->update();
        } else if (auto* l = dynamic_cast<LineObject*>(obj)) {
            Point3D S = l->getStartPoint3D();
            Point3D E = l->getEndPoint3D();
            QVector3D center(0,0,0);
            if (cm == ScaleDialog::Center::ObjectCenter) center = QVector3D((S.x()+E.x())/2.0, (S.y()+E.y())/2.0, (S.z()+E.z())/2.0);
            else if (cm == ScaleDialog::Center::Custom) center = QVector3D(dlg.cx(), dlg.cy(), dlg.cz());
            QVector3D sP = scalePoint(QVector3D(S.x(), S.y(), S.z()), center);
            QVector3D eP = scalePoint(QVector3D(E.x(), E.y(), E.z()), center);
            l->setStart3D(Point3D(sP.x(), sP.y(), sP.z()));
            l->setEnd3D(Point3D(eP.x(), eP.y(), eP.z()));
            l->update();
        } else {
            // Fallback: 2D scale
            obj->scale(sx, sy);
        }
    }
    for (auto* top : selected) {
        if (auto* g = dynamic_cast<GroupObject*>(top)) g->recalculateBounds();
    }
    updateObjectTree();
    m_graphicsScene->update();
}

void MainWindow::onMirrorMode()
{
    QVector<GraphicObject*> selected;
    for (auto* o : m_interactionManager->getSelectedObjects()) if (o) selected.append(o);
    QVector<GraphicObject*> targets;
    std::function<void(GraphicObject*)> addObj = [&](GraphicObject* obj){
        if (auto* g = dynamic_cast<GroupObject*>(obj)) {
            for (auto* child : g->getObjects()) addObj(child);
        } else if (obj) {
            targets.append(obj);
        }
    };
    for (auto* o : selected) addObj(o);
    if (targets.isEmpty()) { m_statusLabel->setText("Select object(s) first"); return; }
    MirrorDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    MirrorDialog::Mode mode = dlg.mode();
    MirrorDialog::Center cm = dlg.centerMode();
    auto diag = [&](double dx, double dy, double dz){ return TransformMatrix::scaling(dx, dy, dz); };
    auto getMatrix = [&](){
        switch (mode) {
            case MirrorDialog::Mode::Plane: {
                switch (dlg.axis()) { case 'X': return diag(-1,1,1); case 'Y': return diag(1,-1,1); default: return diag(1,1,-1);} }
            case MirrorDialog::Mode::Axis: {
                switch (dlg.axis()) { case 'X': return diag(1,-1,-1); case 'Y': return diag(-1,1,-1); default: return diag(-1,-1,1);} }
            case MirrorDialog::Mode::Origin: return diag(-1,-1,-1);
            case MirrorDialog::Mode::CustomDiagonal: return diag(dlg.invertX()?-1:1, dlg.invertY()?-1:1, dlg.invertZ()?-1:1);
        }
        return diag(1,1,1);
    }();
    auto apply = [&](const QVector3D& p, const QVector3D& c){ return (TransformMatrix::translation(c.x(),c.y(),c.z()) * getMatrix * TransformMatrix::translation(-c.x(),-c.y(),-c.z())).transform(p); };
    for (auto* obj : targets) {
        if (auto* p = dynamic_cast<PointObject*>(obj)) {
            Point3D P = p->getPosition3D();
            QVector3D center(0,0,0);
            if (cm == MirrorDialog::Center::ObjectCenter) center = QVector3D(P.x(),P.y(),P.z());
            else if (cm == MirrorDialog::Center::Custom) center = QVector3D(dlg.cx(), dlg.cy(), dlg.cz());
            QVector3D out = apply(QVector3D(P.x(),P.y(),P.z()), center);
            p->setPosition3D(Point3D(out.x(), out.y(), out.z()));
            p->update();
        } else if (auto* l = dynamic_cast<LineObject*>(obj)) {
            Point3D S = l->getStartPoint3D();
            Point3D E = l->getEndPoint3D();
            QVector3D center(0,0,0);
            if (cm == MirrorDialog::Center::ObjectCenter) center = QVector3D((S.x()+E.x())/2.0, (S.y()+E.y())/2.0, (S.z()+E.z())/2.0);
            else if (cm == MirrorDialog::Center::Custom) center = QVector3D(dlg.cx(), dlg.cy(), dlg.cz());
            QVector3D s = apply(QVector3D(S.x(),S.y(),S.z()), center);
            QVector3D e = apply(QVector3D(E.x(),E.y(),E.z()), center);
            l->setStart3D(Point3D(s.x(), s.y(), s.z()));
            l->setEnd3D(Point3D(e.x(), e.y(), e.z()));
            l->update();
        }
    }
    for (auto* top : selected) {
        if (auto* g = dynamic_cast<GroupObject*>(top)) g->recalculateBounds();
    }
    updateObjectTree();
    m_graphicsScene->update();
}

void MainWindow::onOpenTransformSliders()
{
    QVector<GraphicObject*> targets;
    for (auto* o : m_interactionManager->getSelectedObjects()) {
        if (o) targets.append(o);
    }
    if (targets.isEmpty()) return;
    TransformSlidersDialog dlg(targets, this);
    dlg.exec();
}

// Слоты для взаимодействия с объектами

void MainWindow::onObjectSelected(GraphicObject* obj)
{
    updateObjectTree();
    updateStatusBar();

    if (auto* line = dynamic_cast<LineObject*>(obj)) {
        m_equationEdit->setText(line->equationToString());
        m_equationEdit->setVisible(true);

        Point3D s = line->getStartPoint3D();
        Point3D e = line->getEndPoint3D();
        m_x1Edit->setText(QString::number(s.x()));
        m_y1Edit->setText(QString::number(s.y()));
        m_z1Edit->setText(QString::number(s.z()));
        m_x2Edit->setText(QString::number(e.x()));
        m_y2Edit->setText(QString::number(e.y()));
        m_z2Edit->setText(QString::number(e.z()));

        m_x1Edit->setVisible(true);
        m_y1Edit->setVisible(true);
        m_z1Edit->setVisible(true);
        m_x2Edit->setVisible(true);
        m_y2Edit->setVisible(true);
        m_z2Edit->setVisible(true);

        m_statusLabel->setText("Selected line");
    } else if (obj) {
        QPointF p = obj->pos();
        m_statusLabel->setText(QString("Point (%1, %2, 0)").arg(p.x()).arg(p.y()));
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_z1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
        m_z2Edit->setVisible(false);
    } else {
        m_statusLabel->setText("Ready");
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_z1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
        m_z2Edit->setVisible(false);
    }
}

void MainWindow::onObjectCoordinatesEdited()
{
    GraphicObject* obj = m_interactionManager->getSelectedObject();
    if (!obj) return;

    bool ok1, ok2, ok3;
    double x = m_xEdit->text().toDouble(&ok1);
    double y = m_yEdit->text().toDouble(&ok2);
    double z = m_zEdit->text().toDouble(&ok3);

    if (ok1 && ok2 && ok3) {
        if (auto* point = dynamic_cast<PointObject*>(obj)) {
            // Для точки обновляем 3D позицию
            point->setPosition3D(Point3D(x, y, z));
            point->update();
            m_graphicsScene->update();
        } else {
            // Для других объектов обновляем 2D позицию
            obj->setPos(x, y);
            obj->update();
            m_graphicsScene->update();
        }
    }
}

void MainWindow::onLinePointEdited()
{
    auto* obj = dynamic_cast<LineObject*>(m_interactionManager->getSelectedObject());
    if (!obj) return;

    bool ok1, ok2, ok3, ok4, ok5, ok6;
    double x1 = m_x1Edit->text().toDouble(&ok1);
    double y1 = m_y1Edit->text().toDouble(&ok2);
    double z1 = m_z1Edit->text().toDouble(&ok5);
    double x2 = m_x2Edit->text().toDouble(&ok3);
    double y2 = m_y2Edit->text().toDouble(&ok4);
    double z2 = m_z2Edit->text().toDouble(&ok6);

    if (ok1 && ok2 && ok3 && ok4 && ok5 && ok6) {
        obj->setStart3D(Point3D(x1, y1, z1));
        obj->setEnd3D(Point3D(x2, y2, z2));

        // Перерисовать сцену
        obj->update();
        m_graphicsScene->update();

        // Обновляем формулу
        m_equationEdit->setText(obj->equationToString());
    }
}

void MainWindow::onObjectCreated(GraphicObject* obj)
{
    updateObjectTree();
    updateStatusBar();
}

void MainWindow::onObjectDeleted(GraphicObject* obj)
{
    Q_UNUSED(obj);
    updateObjectTree();
    updateStatusBar();
}

void MainWindow::onObjectModified(GraphicObject* obj)
{
    if (!obj) return;

    updateObjectTree();

    if (auto* line = dynamic_cast<LineObject*>(obj)) {
        m_equationEdit->setText(line->equationToString());
        Point3D s = line->getStartPoint3D();
        Point3D e = line->getEndPoint3D();
        m_x1Edit->setText(QString::number(s.x()));
        m_y1Edit->setText(QString::number(s.y()));
        m_z1Edit->setText(QString::number(s.z()));
        m_x2Edit->setText(QString::number(e.x()));
        m_y2Edit->setText(QString::number(e.y()));
        m_z2Edit->setText(QString::number(e.z()));
    }

    m_statusLabel->setText(obj->getObjectInfo());
}

void MainWindow::onStatusChanged(const QString& status)
{
    m_statusLabel->setText(status);
}

void MainWindow::onTreeItemClicked(QTreeWidgetItem* item, int column)
{
    Q_UNUSED(column);
    
    if (item) {
        void* ptr = item->data(0, Qt::UserRole).value<void*>();
        GraphicObject* obj = static_cast<GraphicObject*>(ptr);
        m_interactionManager->selectObject(obj);
        m_interactionManager->selectObjects({ obj });
    } else {
        m_interactionManager->clearSelection();
    }
}

void MainWindow::onShowTrimetricProjection()
{
    if (!m_trimetricWindow) {
        m_trimetricWindow = new TrimetricProjectionWindow(this);
    }
    
    // Получаем все объекты из сцены
    QList<GraphicObject*> objects;
    for (QGraphicsItem* item : m_graphicsScene->items()) {
        if (auto* obj = dynamic_cast<GraphicObject*>(item)) {
            // Показываем только верхнеуровневые объекты (не входящие в группы)
            if (!obj->isGrouped()) {
                objects.append(obj);
            }
        }
    }
    
    m_trimetricWindow->setObjects(objects);
    m_trimetricWindow->show();
    m_trimetricWindow->raise();
    m_trimetricWindow->activateWindow();
}

void MainWindow::onShowTrimetricForGroup()
{
    QList<GraphicObject*> targets;
    auto* obj = m_interactionManager->getSelectedObject();
    if (auto* group = dynamic_cast<GroupObject*>(obj)) {
        targets.append(group);
    } else {
        // Ничего не делаем если не группа
        m_statusLabel->setText("Select a group for trimetric view");
        return;
    }
    // Открываем отдельное окно (каждый раз новое)
    auto* triWin = new TrimetricProjectionWindow();
    triWin->setAttribute(Qt::WA_DeleteOnClose, true);
    triWin->setWindowTitle("Trimetric Projection - Group");
    triWin->setObjects(targets);
    triWin->show();
    triWin->raise();
    triWin->activateWindow();
}
