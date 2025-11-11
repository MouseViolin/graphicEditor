#include "CreateLineDialog.h"
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QFormLayout>

static void setupSpin(QDoubleSpinBox* s) {
    s->setRange(-1e9, 1e9);
    s->setDecimals(3);
    s->setSingleStep(1.0);
}

CreateLineDialog::CreateLineDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Create Line");
    auto* layout = new QFormLayout(this);
    m_x1 = new QDoubleSpinBox(this); setupSpin(m_x1);
    m_y1 = new QDoubleSpinBox(this); setupSpin(m_y1);
    m_z1 = new QDoubleSpinBox(this); setupSpin(m_z1);
    m_x2 = new QDoubleSpinBox(this); setupSpin(m_x2);
    m_y2 = new QDoubleSpinBox(this); setupSpin(m_y2);
    m_z2 = new QDoubleSpinBox(this); setupSpin(m_z2);

    layout->addRow("x1:", m_x1);
    layout->addRow("y1:", m_y1);
    layout->addRow("z1:", m_z1);
    layout->addRow("x2:", m_x2);
    layout->addRow("y2:", m_y2);
    layout->addRow("z2:", m_z2);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

double CreateLineDialog::x1() const { return m_x1->value(); }
double CreateLineDialog::y1() const { return m_y1->value(); }
double CreateLineDialog::z1() const { return m_z1->value(); }
double CreateLineDialog::x2() const { return m_x2->value(); }
double CreateLineDialog::y2() const { return m_y2->value(); }
double CreateLineDialog::z2() const { return m_z2->value(); }



