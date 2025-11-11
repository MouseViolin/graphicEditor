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
#include <QKeyEvent>
#include "../interaction/InteractionManager.h"
#include "../graphics/GraphicObject.h"
#include "CustomGraphicsView.h"
#include "CustomGraphicsScene.h"
#include "TrimetricProjectionWindow.h"
#include "CreatePointDialog.h"
#include "CreateLineDialog.h"
#include "TransformSlidersDialog.h"
#include "RotateDialog.h"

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
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    // Слоты для кнопок инструментов
    void onSelectMode();
    void onCreatePointMode();
    void onCreateLineMode();
    void onCreateCube();
    void onOpenTransformSliders();
    void onDeleteMode();
    void onToggleGrid();
    
    // Слоты для трансформаций
    void onMoveMode();
    void onRotateMode();
    void onScaleMode();
    void onMirrorMode();
    
    // Слоты для взаимодействия с объектами
    void onObjectSelected(GraphicObject* obj);
    void onObjectCreated(GraphicObject* obj);
    void onObjectDeleted(GraphicObject* obj);
    void onObjectModified(GraphicObject* obj);
    void onStatusChanged(const QString& status);
    void onEquationEdited();
    void onLinePointEdited();
    void onObjectCoordinatesEdited();
    void onGroupSelected();
    void onUngroupSelected();
    void onShowTrimetricProjection();
    void onShowTrimetricForGroup();
    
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
    QPushButton* m_createPointButton;
    QPushButton* m_createLineButton;
    QPushButton* m_createCubeButton;
    QPushButton* m_deleteButton;
    QPushButton* m_gridButton;
    // QPushButton* m_transformButton; // removed
    
    // Кнопки трансформаций
    QPushButton* m_moveButton;
    QPushButton* m_rotateButton;
    QPushButton* m_scaleButton;
    QPushButton* m_mirrorButton;
    
    // Менеджер взаимодействия
    InteractionManager* m_interactionManager;
    
    // Состояние
    bool m_showGrid;
    QLabel* m_statusLabel;
    QLineEdit* m_equationEdit;
    
    // Поля для координат объекта (3D)
    QLineEdit* m_xEdit;
    QLineEdit* m_yEdit;
    QLineEdit* m_zEdit;
    
    // Поля для точек линии (2D -> 3D)
    QLineEdit* m_x1Edit;
    QLineEdit* m_y1Edit;
    QLineEdit* m_z1Edit;
    QLineEdit* m_x2Edit;
    QLineEdit* m_y2Edit;
    QLineEdit* m_z2Edit;
    QAction* m_groupAction;
    QAction* m_ungroupAction;
    QAction* m_trimetricAction;
    QPushButton* m_trimetricGroupButton;
    
    // Окно триметрической проекции
    TrimetricProjectionWindow* m_trimetricWindow;
};

#endif // MAINWINDOW_H
