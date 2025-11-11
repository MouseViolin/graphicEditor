#include "TransformSlidersDialog.h"
#include <QSlider>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include "../graphics/GraphicObject.h"
#include "../graphics/PointObject.h"
#include "../graphics/LineObject.h"

TransformSlidersDialog::TransformSlidersDialog(const QVector<GraphicObject*>& targets, QWidget* parent)
    : QDialog(parent), m_targets(targets)
{
    setWindowTitle("Translate by axes");
    auto* layout = new QGridLayout(this);

    m_sx = new QSlider(Qt::Horizontal, this);
    m_sy = new QSlider(Qt::Horizontal, this);
    m_sz = new QSlider(Qt::Horizontal, this);
    for (auto* s : {m_sx, m_sy, m_sz}) { s->setRange(-1000, 1000); }

    m_dx = new QDoubleSpinBox(this); m_dx->setRange(-1e9, 1e9); m_dx->setDecimals(3);
    m_dy = new QDoubleSpinBox(this); m_dy->setRange(-1e9, 1e9); m_dy->setDecimals(3);
    m_dz = new QDoubleSpinBox(this); m_dz->setRange(-1e9, 1e9); m_dz->setDecimals(3);

    int r = 0;
    layout->addWidget(new QLabel("dx"), r, 0); layout->addWidget(m_sx, r, 1); layout->addWidget(m_dx, r, 2); r++;
    layout->addWidget(new QLabel("dy"), r, 0); layout->addWidget(m_sy, r, 1); layout->addWidget(m_dy, r, 2); r++;
    layout->addWidget(new QLabel("dz"), r, 0); layout->addWidget(m_sz, r, 1); layout->addWidget(m_dz, r, 2); r++;

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons, r, 0, 1, 3);

    // Больше не применяем на лету — только по ОК
    connect(m_dx, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &TransformSlidersDialog::onXChanged);
    connect(m_dy, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &TransformSlidersDialog::onYChanged);
    connect(m_dz, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &TransformSlidersDialog::onZChanged);
    connect(m_sx, &QSlider::valueChanged, this, &TransformSlidersDialog::onSliderX);
    connect(m_sy, &QSlider::valueChanged, this, &TransformSlidersDialog::onSliderY);
    connect(m_sz, &QSlider::valueChanged, this, &TransformSlidersDialog::onSliderZ);
}

void TransformSlidersDialog::apply(double x, double y, double z)
{
    for (auto* obj : m_targets) {
        if (!obj) continue;
        if (auto* p = dynamic_cast<PointObject*>(obj)) {
            Point3D pos = p->getPosition3D();
            p->setPosition3D(Point3D(pos.x() + x, pos.y() + y, pos.z() + z));
        } else if (auto* l = dynamic_cast<LineObject*>(obj)) {
            Point3D s = l->getStartPoint3D();
            Point3D e = l->getEndPoint3D();
            l->setStart3D(Point3D(s.x() + x, s.y() + y, s.z() + z));
            l->setEnd3D(Point3D(e.x() + x, e.y() + y, e.z() + z));
        } else {
            obj->translate(x, y);
        }
        obj->update();
    }
}

void TransformSlidersDialog::onXChanged(double value) { m_sx->blockSignals(true); m_sx->setValue(static_cast<int>(value)); m_sx->blockSignals(false); }
void TransformSlidersDialog::onYChanged(double value) { m_sy->blockSignals(true); m_sy->setValue(static_cast<int>(value)); m_sy->blockSignals(false); }
void TransformSlidersDialog::onZChanged(double value) { m_sz->blockSignals(true); m_sz->setValue(static_cast<int>(value)); m_sz->blockSignals(false); }
void TransformSlidersDialog::onSliderX(int value) { m_dx->blockSignals(true); m_dx->setValue(value); m_dx->blockSignals(false); }
void TransformSlidersDialog::onSliderY(int value) { m_dy->blockSignals(true); m_dy->setValue(value); m_dy->blockSignals(false); }
void TransformSlidersDialog::onSliderZ(int value) { m_dz->blockSignals(true); m_dz->setValue(value); m_dz->blockSignals(false); }

double TransformSlidersDialog::dx() const { return m_dx->value(); }
double TransformSlidersDialog::dy() const { return m_dy->value(); }
double TransformSlidersDialog::dz() const { return m_dz->value(); }


