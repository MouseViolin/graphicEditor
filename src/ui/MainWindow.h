#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTreeWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStatusBar>
#include <QMouseEvent>
#include "../interaction/InteractionManager.h"
#include "../graphics/GraphicObject.h"
#include "CustomGraphicsView.h"
#include "CustomGraphicsScene.h"

QT_BEGIN_NAMESPACE
class QAction;
class QMenu;
QT_END_NAMESPACE

/**
 * @brief Главное окно приложения
 * 
 * Содержит:
 * - Область рисования (QGraphicsView)
 * - Панель инструментов
 * - Дерево объектов
 * - Статусную строку
 * - Координатную сетку
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private slots:
    // Слоты для кнопок инструментов
    void onSelectMode();
    void onCreateMode();
    void onEditMode();
    void onDeleteMode();
    void onToggleGrid();
    
    // Слоты для взаимодействия с объектами
    void onObjectSelected(GraphicObject* obj);
    void onObjectCreated(GraphicObject* obj);
    void onObjectDeleted(GraphicObject* obj);
    void onObjectModified(GraphicObject* obj);
    void onStatusChanged(const QString& status);
    void onEquationEdited();
    void onLinePointEdited();
    void onGroupSelected();
    void onUngroupSelected();
    
    // Слоты для дерева объектов
    void onTreeItemClicked(QTreeWidgetItem* item, int column);

private:
    // Создание интерфейса
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupObjectTree();
    void setupGraphicsView();
    void setupGroupActions();
    
    // Обновление интерфейса
    void updateToolButtons();
    void updateObjectTree();
    void updateStatusBar();
    
    // Обработка событий мыши
    QPointF getScenePosition(QMouseEvent* event) const;
    QPointF getCorrectScenePos(QMouseEvent* event, InteractionMode mode) const;
    
    // Компоненты интерфейса
    CustomGraphicsView* m_graphicsView;
    CustomGraphicsScene* m_graphicsScene;
    QTreeWidget* m_objectTree;
    QStatusBar* m_statusBar;
    
    // Кнопки инструментов
    QPushButton* m_selectButton;
    QPushButton* m_createButton;
    QPushButton* m_editButton;
    QPushButton* m_deleteButton;
    QPushButton* m_gridButton;
    
    // Менеджер взаимодействия
    InteractionManager* m_interactionManager;
    
    // Состояние
    bool m_showGrid;
    QLabel* m_statusLabel;
    QLineEdit* m_equationEdit;
    QLineEdit* m_x1Edit;
    QLineEdit* m_y1Edit;
    QLineEdit* m_x2Edit;
    QLineEdit* m_y2Edit;
    QAction* m_groupAction;
    QAction* m_ungroupAction;
};

#endif // MAINWINDOW_H
