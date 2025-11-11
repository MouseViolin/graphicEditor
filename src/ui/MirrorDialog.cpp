#include "MirrorDialog.h"
#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QDialogButtonBox>

MirrorDialog::MirrorDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Mirror");
    auto* layout = new QFormLayout(this);
    m_mode = new QComboBox(this);
    m_mode->addItems({"Plane (X/Y/Z)", "Axis (X/Y/Z)", "Origin", "Custom diagonal"});
    m_axis = new QComboBox(this);
    m_axis->addItems({"X","Y","Z"});
    m_invX = new QCheckBox("Invert X", this);
    m_invY = new QCheckBox("Invert Y", this);
    m_invZ = new QCheckBox("Invert Z", this);

    m_center = new QComboBox(this);
    m_center->addItems({"Origin (0,0,0)", "Object center", "Custom"});
    m_cx = new QDoubleSpinBox(this); m_cx->setRange(-1e9,1e9); m_cx->setDecimals(3);
    m_cy = new QDoubleSpinBox(this); m_cy->setRange(-1e9,1e9); m_cy->setDecimals(3);
    m_cz = new QDoubleSpinBox(this); m_cz->setRange(-1e9,1e9); m_cz->setDecimals(3);

    layout->addRow("Mode:", m_mode);
    layout->addRow("Axis:", m_axis);
    layout->addRow(m_invX);
    layout->addRow(m_invY);
    layout->addRow(m_invZ);
    layout->addRow("Center:", m_center);
    layout->addRow("Cx:", m_cx);
    layout->addRow("Cy:", m_cy);
    layout->addRow("Cz:", m_cz);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

MirrorDialog::Mode MirrorDialog::mode() const {
    switch (m_mode->currentIndex()) {
        case 0: return Mode::Plane;
        case 1: return Mode::Axis;
        case 2: return Mode::Origin;
        default: return Mode::CustomDiagonal;
    }
}

char MirrorDialog::axis() const { return m_axis->currentText().isEmpty() ? 'Z' : m_axis->currentText()[0].toLatin1(); }
bool MirrorDialog::invertX() const { return m_invX->isChecked(); }
bool MirrorDialog::invertY() const { return m_invY->isChecked(); }
bool MirrorDialog::invertZ() const { return m_invZ->isChecked(); }

MirrorDialog::Center MirrorDialog::centerMode() const {
    switch (m_center->currentIndex()) {
        case 0: return Center::Origin;
        case 1: return Center::ObjectCenter;
        default: return Center::Custom;
    }
}
double MirrorDialog::cx() const { return m_cx->value(); }
double MirrorDialog::cy() const { return m_cy->value(); }
double MirrorDialog::cz() const { return m_cz->value(); }



