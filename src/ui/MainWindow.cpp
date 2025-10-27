#include "MainWindow.h"
#include "../graphics/LineObject.h"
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

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_showGrid(false)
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
    
    // Подключаем сигналы от CustomGraphicsView
    connect(m_graphicsView, &CustomGraphicsView::mousePressed,
            this, &MainWindow::mousePressEvent);
    connect(m_graphicsView, &CustomGraphicsView::mouseMoved,
            this, &MainWindow::mouseMoveEvent);
    connect(m_graphicsView, &CustomGraphicsView::mouseReleased,
            this, &MainWindow::mouseReleaseEvent);
    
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
    m_createButton = new QPushButton("Create Line");
    m_editButton = new QPushButton("Edit");
    m_deleteButton = new QPushButton("Delete");
    m_gridButton = new QPushButton("Show Grid");
    
    // Подключаем кнопки
    connect(m_selectButton, &QPushButton::clicked, this, &MainWindow::onSelectMode);
    connect(m_createButton, &QPushButton::clicked, this, &MainWindow::onCreateMode);
    connect(m_editButton, &QPushButton::clicked, this, &MainWindow::onEditMode);
    connect(m_deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteMode);
    connect(m_gridButton, &QPushButton::clicked, this, &MainWindow::onToggleGrid);
    
    // Добавляем кнопки в layout
    leftLayout->addWidget(m_selectButton);
    leftLayout->addWidget(m_createButton);
    leftLayout->addWidget(m_editButton);
    leftLayout->addWidget(m_deleteButton);
    leftLayout->addWidget(m_gridButton);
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
}

void MainWindow::setupGroupActions()
{
    m_groupAction = new QAction("Group", this);
    m_groupAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
    connect(m_groupAction, &QAction::triggered, this, &MainWindow::onGroupSelected);

    m_ungroupAction = new QAction("Ungroup", this);
    m_ungroupAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_G));
    connect(m_ungroupAction, &QAction::triggered, this, &MainWindow::onUngroupSelected);

    addAction(m_groupAction);
    addAction(m_ungroupAction);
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

    // Поля для точек линии
    m_x1Edit = new QLineEdit(); m_x1Edit->setFixedWidth(50);
    m_y1Edit = new QLineEdit(); m_y1Edit->setFixedWidth(50);
    m_x2Edit = new QLineEdit(); m_x2Edit->setFixedWidth(50);
    m_y2Edit = new QLineEdit(); m_y2Edit->setFixedWidth(50);

    m_statusBar->addPermanentWidget(new QLabel("x1=")); m_statusBar->addPermanentWidget(m_x1Edit);
    m_statusBar->addPermanentWidget(new QLabel("y1=")); m_statusBar->addPermanentWidget(m_y1Edit);
    m_statusBar->addPermanentWidget(new QLabel("x2=")); m_statusBar->addPermanentWidget(m_x2Edit);
    m_statusBar->addPermanentWidget(new QLabel("y2=")); m_statusBar->addPermanentWidget(m_y2Edit);

    m_x1Edit->setVisible(false); m_y1Edit->setVisible(false);
    m_x2Edit->setVisible(false); m_y2Edit->setVisible(false);

    // Сигналы для изменения координат
    connect(m_x1Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_y1Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_x2Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
    connect(m_y2Edit, &QLineEdit::editingFinished, this, &MainWindow::onLinePointEdited);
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
    m_createButton->setStyleSheet("");
    m_editButton->setStyleSheet("");
    m_deleteButton->setStyleSheet("");
    
    // Подсвечиваем активную кнопку
    switch (m_interactionManager->getMode()) {
        case InteractionMode::Select:
            m_selectButton->setStyleSheet("background-color: lightblue;");
            break;
        case InteractionMode::Create:
            m_createButton->setStyleSheet("background-color: lightgreen;");
            break;
        case InteractionMode::Edit:
            m_editButton->setStyleSheet("background-color: lightyellow;");
            break;
        case InteractionMode::Delete:
            m_deleteButton->setStyleSheet("background-color: lightcoral;");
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
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
        return;
    }

    if (auto* line = dynamic_cast<LineObject*>(selected)) {
        m_equationEdit->setText(line->equationToString());
        m_equationEdit->setVisible(true);

        m_x1Edit->setText(QString::number(line->getStartPoint().x()));
        m_y1Edit->setText(QString::number(line->getStartPoint().y()));
        m_x2Edit->setText(QString::number(line->getEndPoint().x()));
        m_y2Edit->setText(QString::number(line->getEndPoint().y()));

        m_x1Edit->setVisible(true);
        m_y1Edit->setVisible(true);
        m_x2Edit->setVisible(true);
        m_y2Edit->setVisible(true);

        m_statusLabel->setText("Selected line");
    } else {
        QPointF p = selected->pos();
        m_statusLabel->setText(QString("Point (%1, %2)").arg(p.x()).arg(p.y()));
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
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

void MainWindow::onCreateMode()
{
    m_interactionManager->setMode(InteractionMode::Create);
    updateToolButtons();
}

void MainWindow::onEditMode()
{
    m_interactionManager->setMode(InteractionMode::Edit);
    updateToolButtons();
}

void MainWindow::onDeleteMode()
{
    m_interactionManager->setMode(InteractionMode::Delete);
    updateToolButtons();
}

void MainWindow::onToggleGrid()
{
    m_showGrid = !m_showGrid;
    m_graphicsScene->setShowGrid(m_showGrid);
    updateToolButtons();
}

// Слоты для взаимодействия с объектами

void MainWindow::onObjectSelected(GraphicObject* obj)
{
    updateObjectTree();
    updateStatusBar();

    if (auto* line = dynamic_cast<LineObject*>(obj)) {
        m_equationEdit->setText(line->equationToString());
        m_equationEdit->setVisible(true);

        m_x1Edit->setText(QString::number(line->getStartPoint().x()));
        m_y1Edit->setText(QString::number(line->getStartPoint().y()));
        m_x2Edit->setText(QString::number(line->getEndPoint().x()));
        m_y2Edit->setText(QString::number(line->getEndPoint().y()));

        m_x1Edit->setVisible(true);
        m_y1Edit->setVisible(true);
        m_x2Edit->setVisible(true);
        m_y2Edit->setVisible(true);

        m_statusLabel->setText("Selected line");
    } else if (obj) {
        QPointF p = obj->pos();
        m_statusLabel->setText(QString("Point (%1, %2)").arg(p.x()).arg(p.y()));
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
    } else {
        m_statusLabel->setText("Ready");
        m_equationEdit->setVisible(false);
        m_x1Edit->setVisible(false);
        m_y1Edit->setVisible(false);
        m_x2Edit->setVisible(false);
        m_y2Edit->setVisible(false);
    }
}

void MainWindow::onLinePointEdited()
{
    auto* obj = dynamic_cast<LineObject*>(m_interactionManager->getSelectedObject());
    if (!obj) return;

    bool ok1, ok2, ok3, ok4;
    double x1 = m_x1Edit->text().toDouble(&ok1);
    double y1 = m_y1Edit->text().toDouble(&ok2);
    double x2 = m_x2Edit->text().toDouble(&ok3);
    double y2 = m_y2Edit->text().toDouble(&ok4);

    if (ok1 && ok2 && ok3 && ok4) {
        obj->setStart(QPointF(x1, y1));
        obj->setEnd(QPointF(x2, y2));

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
        m_x1Edit->setText(QString::number(line->getStartPoint().x()));
        m_y1Edit->setText(QString::number(line->getStartPoint().y()));
        m_x2Edit->setText(QString::number(line->getEndPoint().x()));
        m_y2Edit->setText(QString::number(line->getEndPoint().y()));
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
    } else {
        m_interactionManager->clearSelection();
    }
}
