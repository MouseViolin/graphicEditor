#include "RotateDialog.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QFormLayout>
#include <QDialogButtonBox>

RotateDialog::RotateDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Rotate");
    auto* layout = new QFormLayout(this);

    m_axis = new QComboBox(this);
    m_axis->addItems({"X","Y","Z"});

    m_slider = new QSlider(Qt::Horizontal, this);
    m_slider->setRange(-180, 180);
    m_angle = new QDoubleSpinBox(this);
    m_angle->setRange(-360.0, 360.0);
    m_angle->setDecimals(2);

    m_center = new QComboBox(this);
    m_center->addItems({"Origin (0,0,0)", "Object center", "Custom"});
    m_cx = new QDoubleSpinBox(this); m_cx->setRange(-1e9,1e9); m_cx->setDecimals(3);
    m_cy = new QDoubleSpinBox(this); m_cy->setRange(-1e9,1e9); m_cy->setDecimals(3);
    m_cz = new QDoubleSpinBox(this); m_cz->setRange(-1e9,1e9); m_cz->setDecimals(3);

    layout->addRow("Axis:", m_axis);
    layout->addRow("Angle slider:", m_slider);
    layout->addRow("Angle (deg):", m_angle);
    layout->addRow("Center:", m_center);
    layout->addRow("Cx:", m_cx);
    layout->addRow("Cy:", m_cy);
    layout->addRow("Cz:", m_cz);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    connect(m_slider, &QSlider::valueChanged, this, &RotateDialog::onSliderChanged);
    connect(m_angle, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RotateDialog::onAngleChanged);
}

void RotateDialog::onSliderChanged(int v)
{
    m_angle->blockSignals(true);
    m_angle->setValue(v);
    m_angle->blockSignals(false);
}

void RotateDialog::onAngleChanged(double v)
{
    m_slider->blockSignals(true);
    m_slider->setValue(static_cast<int>(v));
    m_slider->blockSignals(false);
}

double RotateDialog::angleDeg() const { return m_angle->value(); }
char RotateDialog::axis() const { return m_axis->currentText().isEmpty() ? 'Z' : m_axis->currentText()[0].toLatin1(); }
RotateDialog::Center RotateDialog::centerMode() const {
    switch (m_center->currentIndex()) {
        case 0: return Center::Origin;
        case 1: return Center::ObjectCenter;
        default: return Center::Custom;
    }
}
double RotateDialog::cx() const { return m_cx->value(); }
double RotateDialog::cy() const { return m_cy->value(); }
double RotateDialog::cz() const { return m_cz->value(); }



