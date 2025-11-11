#include "TrimetricProjectionWindow.h"
#include "../graphics/PointObject.h"
#include "../graphics/LineObject.h"
#include "../graphics/GroupObject.h"
#include <QPainter>
#include <QGraphicsLineItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QDebug>
#include <cmath>

TrimetricProjectionWindow::TrimetricProjectionWindow(QWidget* parent)
    : QWidget(parent)
    , m_fDeg(DEFAULT_F)
    , m_tDeg(DEFAULT_T)
    , m_zc(DEFAULT_ZC)
    , m_scale(DEFAULT_SCALE)
{
    setupUI();
    setupProjectionControls();
    updateProjection();
}

TrimetricProjectionWindow::~TrimetricProjectionWindow()
{
}

void TrimetricProjectionWindow::setupUI()
{
    setWindowTitle("Триметрическая проекция");
    setMinimumSize(800, 600);
    resize(1000, 700);
    
    m_mainLayout = new QVBoxLayout(this);
    
    m_graphicsScene = new QGraphicsScene(this);
    m_graphicsView = new QGraphicsView(m_graphicsScene);
    m_graphicsView->setRenderHint(QPainter::Antialiasing);
    m_graphicsView->setBackgroundBrush(Qt::white);
    m_graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
    m_graphicsView->scale(1, -1);  // Инвертируем Y для правильной системы координат
    
    m_mainLayout->addWidget(m_graphicsView);
    
    m_controlsLayout = new QHBoxLayout();
    m_mainLayout->addLayout(m_controlsLayout);
    
    m_infoLabel = new QLabel("Триметрическая проекция");
    m_infoLabel->setWordWrap(true);
    m_controlsLayout->addWidget(m_infoLabel);
    
    m_metricsLabel = new QLabel("");
    m_metricsLabel->setWordWrap(true);
    m_controlsLayout->addWidget(m_metricsLabel);
    
    m_controlsLayout->addStretch();
}

void TrimetricProjectionWindow::setupProjectionControls()
{
    m_triGroup = new QGroupBox("Параметры проекции");
    QVBoxLayout* triLayout = new QVBoxLayout(m_triGroup);
    
    // f (угол вокруг OX)
    QHBoxLayout* fLay = new QHBoxLayout();
    fLay->addWidget(new QLabel("f (угол OX, °):"));
    m_fSpin = new QDoubleSpinBox();
    m_fSpin->setRange(-360, 360);
    m_fSpin->setDecimals(2);
    m_fSpin->setValue(m_fDeg);
    fLay->addWidget(m_fSpin);
    triLayout->addLayout(fLay);
    
    // t (угол вокруг OY)
    QHBoxLayout* tLay = new QHBoxLayout();
    tLay->addWidget(new QLabel("t (угол OY, °):"));
    m_tSpin = new QDoubleSpinBox();
    m_tSpin->setRange(-360, 360);
    m_tSpin->setDecimals(2);
    m_tSpin->setValue(m_tDeg);
    tLay->addWidget(m_tSpin);
    triLayout->addLayout(tLay);
    
    // Zc (расстояние до экрана)
    QHBoxLayout* zLay = new QHBoxLayout();
    zLay->addWidget(new QLabel("Zc (расстояние):"));
    m_zcSpin = new QDoubleSpinBox();
    m_zcSpin->setRange(0.1, 1000);
    m_zcSpin->setDecimals(2);
    m_zcSpin->setValue(m_zc);
    zLay->addWidget(m_zcSpin);
    triLayout->addLayout(zLay);
    
    m_controlsLayout->addWidget(m_triGroup);
    
    m_resetButton = new QPushButton("Сброс");
    m_controlsLayout->addWidget(m_resetButton);
    
    // Подключение сигналов
    connect(m_fSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            [this](double v){ m_fDeg = v; updateProjection(); });
    connect(m_tSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            [this](double v){ m_tDeg = v; updateProjection(); });
    connect(m_zcSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            [this](double v){ m_zc = v; updateProjection(); });
    connect(m_resetButton, &QPushButton::clicked, this, &TrimetricProjectionWindow::onResetView);
}

void TrimetricProjectionWindow::setObjects(const QList<GraphicObject*>& objects)
{
    m_objects = objects;
    updateProjection();
}

void TrimetricProjectionWindow::addObject(GraphicObject* obj)
{
    if (obj && !m_objects.contains(obj)) {
        m_objects.append(obj);
        updateProjection();
    }
}

void TrimetricProjectionWindow::removeObject(GraphicObject* obj)
{
    if (m_objects.removeOne(obj)) {
        updateProjection();
    }
}

void TrimetricProjectionWindow::clearObjects()
{
    m_objects.clear();
    updateProjection();
}

void TrimetricProjectionWindow::resetView()
{
    m_fDeg = DEFAULT_F;
    m_tDeg = DEFAULT_T;
    m_zc = DEFAULT_ZC;
    
    m_fSpin->setValue(m_fDeg);
    m_tSpin->setValue(m_tDeg);
    m_zcSpin->setValue(m_zc);
    
    updateProjection();
}

QPointF TrimetricProjectionWindow::project3DTo2D(const Point3D& point3D) const
{
    double f = m_fDeg * M_PI / 180.0;
    double t = m_tDeg * M_PI / 180.0;
    double cf = cos(f), sf = sin(f);
    double ct = cos(t), st = sin(t);
    double Zc = m_zc;

    // Матрица, записанная строго построчно (как в ТЗ)
    // r0: [ a00, a01, a02, a03 ]
    // r1: [ a10, a11, a12, a13 ]
    // r2: [ a20, a21, a22, a23 ]
    // r3: [ a30, a31, a32, a33 ]
    double M[4][4];

    M[0][0] = cf;        M[0][1] = sf * st;  M[0][2] = 0.0;  M[0][3] = (sf * ct) / Zc;
    M[1][0] = 0.0;       M[1][1] = ct;       M[1][2] = 0.0;  M[1][3] = (-st) / Zc;
    M[2][0] = sf;        M[2][1] = -cf * st; M[2][2] = 0.0;  M[2][3] = (-cf * ct) / Zc;
    M[3][0] = 0.0;       M[3][1] = 0.0;       M[3][2] = 0.0;  M[3][3] = 1.0;

    // Входной row-вектор v = [x y z 1]
    double v[4];
    v[0] = point3D.x();
    v[1] = point3D.y();
    v[2] = point3D.z();
    v[3] = 1.0;

    // result = v_row * M  (результат в res[0..3])
    double res[4] = {0.0, 0.0, 0.0, 0.0};
    for (int j = 0; j < 4; ++j) {
        // res[j] = sum_{i=0..3} v[i] * M[i][j]
        for (int i = 0; i < 4; ++i) {
            res[j] += v[i] * M[i][j];
        }
    }

    double X = res[0];
    double Y = res[1];
    double Z = res[2];
    double W = res[3];

    // Защитное условие на случай W близкого к нулю
    if (fabs(W) < 1e-12) W = 1e-12;

    double xn = X / W;
    double yn = Y / W;

    qDebug() << "[Trimetric] in3D=" << v[0] << v[1] << v[2]
             << " | Mrow=["
             << M[0][0] << M[0][1] << M[0][2] << M[0][3] << "; "
             << M[1][0] << M[1][1] << M[1][2] << M[1][3] << "; "
             << M[2][0] << M[2][1] << M[2][2] << M[2][3] << "; "
             << M[3][0] << M[3][1] << M[3][2] << M[3][3] << "]"
             << " -> raw=" << X << Y << Z << W
             << " -> norm2D=" << xn << yn;

    return QPointF(xn * m_scale, yn * m_scale);
}

TrimetricProjectionWindow::DistortionCoeffs TrimetricProjectionWindow::calculateDistortion() const
{
    double f = m_fDeg * M_PI / 180.0;
    double t = m_tDeg * M_PI / 180.0;
    
    double cf = cos(f), sf = sin(f);
    double ct = cos(t), st = sin(t);
    
    DistortionCoeffs coeffs;
    coeffs.fx2 = cf * cf + sf * sf * st * st;
    coeffs.fy2 = ct * ct;
    coeffs.fz2 = sf * sf + cf * cf * st * st;
    
    return coeffs;
}

TrimetricProjectionWindow::VanishingPoints TrimetricProjectionWindow::calculateVanishingPoints() const
{
    double f = m_fDeg * M_PI / 180.0;
    double t = m_tDeg * M_PI / 180.0;
    
    double tf = tan(f);
    double tt = tan(t);
    double ct = cos(t);
    
    // Проверка деления на ноль
    if (fabs(tf * ct) < 1e-9 || fabs(tt) < 1e-9) {
        return VanishingPoints{Point3D(1000, 0, 0), Point3D(0, 1000, 0), Point3D(-1000, 0, 0)};
    }
    
    VanishingPoints vp;
    
    // ТСx: x = Zc/(tg f * cos t), y = Zc*tg t, z = 0
    vp.TSx = Point3D(m_zc / (tf * ct), m_zc * tt, 0);
    
    // ТСy: x = 0, y = -Zc/tg t, z = 0
    vp.TSy = Point3D(0, -m_zc / tt, 0);
    
    // ТСz: x = -Zc*tg f/cos t, y = Zc*tg t, z = 0
    vp.TSz = Point3D(-m_zc * tf / ct, m_zc * tt, 0);
    
    return vp;
}

void TrimetricProjectionWindow::updateProjection()
{
    m_graphicsScene->clear();
    
    // Собираем все точки для проекции
    QVector<QLineF> segments;
    QVector<QPointF> points;
    QPointF minPt(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity());
    QPointF maxPt(-std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity());
    
    auto updateBounds = [&](const QPointF& p) {
        minPt.setX(std::min(minPt.x(), p.x()));
        minPt.setY(std::min(minPt.y(), p.y()));
        maxPt.setX(std::max(maxPt.x(), p.x()));
        maxPt.setY(std::max(maxPt.y(), p.y()));
    };
    
    std::function<void(GraphicObject*)> collect = [&](GraphicObject* obj) {
        if (!obj) return;
        
        if (auto* line = dynamic_cast<LineObject*>(obj)) {
            QPointF a = project3DTo2D(line->getStartPoint3D());
            QPointF b = project3DTo2D(line->getEndPoint3D());
            segments.append(QLineF(a, b));
            updateBounds(a);
            updateBounds(b);
            
        } else if (auto* point = dynamic_cast<PointObject*>(obj)) {
            QPointF p = project3DTo2D(point->getPosition3D());
            points.append(p);
            updateBounds(p);
            
        } else if (auto* group = dynamic_cast<GroupObject*>(obj)) {
            for (auto* child : group->getObjects()) {
                collect(child);
            }
        }
    };
    
    for (auto* obj : m_objects) {
        collect(obj);
    }
    
    // Устанавливаем границы сцены
    QRectF bounds;
    if (std::isfinite(minPt.x())) {
        bounds = QRectF(minPt, maxPt).normalized().adjusted(-100, -100, 100, 100);
    } else {
        bounds = QRectF(-300, -300, 600, 600);
    }
    m_graphicsScene->setSceneRect(bounds);
    
    // Рисуем оси координат (с началом в (0,0))
    QPointF origin(0, 0);
    QPen axisPen(Qt::lightGray, 1, Qt::DashLine);
    m_graphicsScene->addLine(QLineF(bounds.left(), 0, bounds.right(), 0), axisPen);
    m_graphicsScene->addLine(QLineF(0, bounds.top(), 0, bounds.bottom()), axisPen);
    
    // Маркер начала координат
    m_graphicsScene->addEllipse(QRectF(-5, -5, 10, 10), QPen(Qt::black, 2), QBrush(Qt::red));
    auto* originText = m_graphicsScene->addSimpleText("O");
    originText->setPos(10, 10);
    originText->setScale(1);  // Компенсируем инверсию
    originText->setTransform(QTransform::fromScale(1, -1), true);
    
    // Рисуем направляющие к точкам схода
    VanishingPoints vp = calculateVanishingPoints();
    
    auto addVanishingPoint = [&](const Point3D& vpt, const QString& label, const QColor& color) {
        QPointF p(vpt.x(), vpt.y());
        
        // Ограничиваем отображение точек схода границами сцены (с запасом)
        QRectF extBounds = bounds.adjusted(-500, -500, 500, 500);
        if (!extBounds.contains(p)) {
            // Обрезаем линию до границ
            QLineF line(origin, p);
            QPointF clipped = p;
            // Простое обрезание по границам
            if (p.x() < extBounds.left()) clipped.setX(extBounds.left());
            if (p.x() > extBounds.right()) clipped.setX(extBounds.right());
            if (p.y() < extBounds.top()) clipped.setY(extBounds.top());
            if (p.y() > extBounds.bottom()) clipped.setY(extBounds.bottom());
            p = clipped;
        }
        
        // Линия от начала координат к точке схода
        m_graphicsScene->addLine(QLineF(origin, p), QPen(color, 1, Qt::DotLine));
        
        // Маркер точки схода
        m_graphicsScene->addEllipse(QRectF(p.x() - 5, p.y() - 5, 10, 10), 
                                    QPen(color, 2), QBrush(Qt::NoBrush));
        
        // Подпись (компенсируем инверсию Y)
        auto* txt = m_graphicsScene->addSimpleText(label);
        txt->setPos(p + QPointF(10, -10));
        txt->setBrush(color);
        txt->setTransform(QTransform::fromScale(1, -1), true);
    };
    
    addVanishingPoint(vp.TSx, "ТСx", Qt::red);
    addVanishingPoint(vp.TSy, "ТСy", Qt::green);
    addVanishingPoint(vp.TSz, "ТСz", Qt::blue);
    
    // Рисуем сегменты объектов
    for (const QLineF& seg : segments) {
        m_graphicsScene->addLine(seg, QPen(Qt::black, 2));
    }
    
    // Рисуем точки
    for (const QPointF& p : points) {
        m_graphicsScene->addEllipse(QRectF(p.x() - 3, p.y() - 3, 6, 6), 
                                    QPen(Qt::blue, 2), QBrush(Qt::blue));
    }
    
    // Обновляем информацию
    DistortionCoeffs dist = calculateDistortion();
    
    m_infoLabel->setText(QString("Параметры:\nf = %1°, t = %2°, Zc = %3\nОбъектов: %4")
                        .arg(m_fDeg, 0, 'f', 2)
                        .arg(m_tDeg, 0, 'f', 2)
                        .arg(m_zc, 0, 'f', 2)
                        .arg(m_objects.size()));
    
    m_metricsLabel->setText(QString("Коэффициенты искажения:\nfx² = %1\nfy² = %2\nfz² = %3\n\n"
                                   "Точки схода:\nТСx = (%4, %5, 0)\nТСy = (%6, %7, 0)\nТСz = (%8, %9, 0)")
                           .arg(dist.fx2, 0, 'f', 4)
                           .arg(dist.fy2, 0, 'f', 4)
                           .arg(dist.fz2, 0, 'f', 4)
                           .arg(vp.TSx.x(), 0, 'f', 2)
                           .arg(vp.TSx.y(), 0, 'f', 2)
                           .arg(vp.TSy.x(), 0, 'f', 2)
                           .arg(vp.TSy.y(), 0, 'f', 2)
                           .arg(vp.TSz.x(), 0, 'f', 2)
                           .arg(vp.TSz.y(), 0, 'f', 2));
}

void TrimetricProjectionWindow::onResetView()
{
    resetView();
}