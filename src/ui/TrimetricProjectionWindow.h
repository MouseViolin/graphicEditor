#ifndef TRIMETRICPROJECTIONWINDOW_H
#define TRIMETRICPROJECTIONWINDOW_H

#include <QWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include "../graphics/GraphicObject.h"
#include "../graphics/Point3D.h"

/**
 * @brief Окно триметрической проекции
 * 
 * Параметры:
 * - f: угол поворота вокруг оси OX (градусы)
 * - t: угол поворота вокруг оси OY (градусы)
 * - Zc: расстояние от наблюдателя до экрана по оси Z
 */
class TrimetricProjectionWindow : public QWidget
{
    Q_OBJECT

public:
    explicit TrimetricProjectionWindow(QWidget* parent = nullptr);
    ~TrimetricProjectionWindow();

    void setObjects(const QList<GraphicObject*>& objects);
    void addObject(GraphicObject* obj);
    void removeObject(GraphicObject* obj);
    void clearObjects();
    void resetView();

public slots:
    void updateProjection();
    void onResetView();

private:
    void setupUI();
    void setupProjectionControls();
    
    // Триметрическая проекция с перспективным делением
    QPointF project3DTo2D(const Point3D& point3D) const;
    
    // Расчет коэффициентов искажения
    struct DistortionCoeffs {
        double fx2, fy2, fz2;
    };
    DistortionCoeffs calculateDistortion() const;
    
    // Расчет точек схода
    struct VanishingPoints {
        Point3D TSx, TSy, TSz;
    };
    VanishingPoints calculateVanishingPoints() const;
    
    // Компоненты интерфейса
    QGraphicsView* m_graphicsView;
    QGraphicsScene* m_graphicsScene;
    QVBoxLayout* m_mainLayout;
    QHBoxLayout* m_controlsLayout;
    
    QGroupBox* m_triGroup;
    QDoubleSpinBox* m_fSpin;
    QDoubleSpinBox* m_tSpin;
    QDoubleSpinBox* m_zcSpin;
    
    QPushButton* m_resetButton;
    QLabel* m_infoLabel;
    QLabel* m_metricsLabel;
    
    QList<GraphicObject*> m_objects;
    
    // Параметры триметрической проекции
    double m_fDeg;   // угол f (градусы)
    double m_tDeg;   // угол t (градусы)
    double m_zc;     // расстояние Zc
    
    double m_scale;  // масштаб отображения (для удобства просмотра)
    
    static constexpr double DEFAULT_F = 30.0;
    static constexpr double DEFAULT_T = 45.0;
    static constexpr double DEFAULT_ZC = 10.0;
    static constexpr double DEFAULT_SCALE = 2.0; // меньше масштаб по умолчанию
};

#endif // TRIMETRICPROJECTIONWINDOW_H