#include "MainWindow.h"
#include "../graphics/LineObject.h"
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

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_showGrid(false)
{
    setupUI();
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
    
    // Меню View
    QMenu* viewMenu = menuBar->addMenu("View");
    QAction* zoomInAction = viewMenu->addAction("Zoom In");
    QAction* zoomOutAction = viewMenu->addAction("Zoom Out");
    QAction* fitToWindowAction = viewMenu->addAction("Fit to Window");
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
    
    // Добавляем все объекты в дерево
    for (QGraphicsItem* item : m_graphicsScene->items()) {
        GraphicObject* obj = dynamic_cast<GraphicObject*>(item);
        if (obj) {
            QTreeWidgetItem* treeItem = new QTreeWidgetItem();
            treeItem->setText(0, obj->getObjectInfo());
            treeItem->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<void*>(obj)));
            m_objectTree->addTopLevelItem(treeItem);
        }
    }
}

void MainWindow::updateStatusBar()
{
    // Статусная строка обновляется через слот onStatusChanged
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
        m_interactionManager->handleMousePress(scenePos, event->button());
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
        m_interactionManager->handleMouseRelease(scenePos, event->button());
    }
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
    Q_UNUSED(obj);
    updateObjectTree();
    updateStatusBar();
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
