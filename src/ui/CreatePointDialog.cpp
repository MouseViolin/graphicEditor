#include "CreatePointDialog.h"
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QFormLayout>

CreatePointDialog::CreatePointDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Create Point");
    auto* layout = new QFormLayout(this);
    m_x = new QDoubleSpinBox(this);
    m_y = new QDoubleSpinBox(this);
    m_z = new QDoubleSpinBox(this);
    for (auto* sb : {m_x, m_y, m_z}) {
        sb->setRange(-1e9, 1e9);
        sb->setDecimals(3);
        sb->setSingleStep(1.0);
    }
    layout->addRow("X:", m_x);
    layout->addRow("Y:", m_y);
    layout->addRow("Z:", m_z);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

double CreatePointDialog::x() const { return m_x->value(); }
double CreatePointDialog::y() const { return m_y->value(); }
double CreatePointDialog::z() const { return m_z->value(); }



