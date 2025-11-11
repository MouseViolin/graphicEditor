#include "ScaleDialog.h"
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>

ScaleDialog::ScaleDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Scale");
    auto* layout = new QFormLayout(this);
    m_sx = new QDoubleSpinBox(this); m_sx->setRange(-1e6,1e6); m_sx->setDecimals(3); m_sx->setValue(1.0);
    m_sy = new QDoubleSpinBox(this); m_sy->setRange(-1e6,1e6); m_sy->setDecimals(3); m_sy->setValue(1.0);
    m_sz = new QDoubleSpinBox(this); m_sz->setRange(-1e6,1e6); m_sz->setDecimals(3); m_sz->setValue(1.0);
    layout->addRow("sx:", m_sx);
    layout->addRow("sy:", m_sy);
    layout->addRow("sz:", m_sz);

    m_center = new QComboBox(this);
    m_center->addItems({"Origin (0,0,0)", "Object center", "Custom"});
    m_cx = new QDoubleSpinBox(this); m_cx->setRange(-1e9,1e9); m_cx->setDecimals(3);
    m_cy = new QDoubleSpinBox(this); m_cy->setRange(-1e9,1e9); m_cy->setDecimals(3);
    m_cz = new QDoubleSpinBox(this); m_cz->setRange(-1e9,1e9); m_cz->setDecimals(3);
    layout->addRow("Center:", m_center);
    layout->addRow("Cx:", m_cx);
    layout->addRow("Cy:", m_cy);
    layout->addRow("Cz:", m_cz);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

double ScaleDialog::sx() const { return m_sx->value(); }
double ScaleDialog::sy() const { return m_sy->value(); }
double ScaleDialog::sz() const { return m_sz->value(); }
ScaleDialog::Center ScaleDialog::centerMode() const {
    switch (m_center->currentIndex()) {
        case 0: return Center::Origin;
        case 1: return Center::ObjectCenter;
        default: return Center::Custom;
    }
}
double ScaleDialog::cx() const { return m_cx->value(); }
double ScaleDialog::cy() const { return m_cy->value(); }
double ScaleDialog::cz() const { return m_cz->value(); }



