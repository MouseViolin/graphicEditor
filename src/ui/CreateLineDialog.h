#ifndef CREATELINEDIALOG_H
#define CREATELINEDIALOG_H

#include <QDialog>

class QDoubleSpinBox;

class CreateLineDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CreateLineDialog(QWidget* parent = nullptr);
    double x1() const; double y1() const; double z1() const;
    double x2() const; double y2() const; double z2() const;

private:
    QDoubleSpinBox* m_x1; QDoubleSpinBox* m_y1; QDoubleSpinBox* m_z1;
    QDoubleSpinBox* m_x2; QDoubleSpinBox* m_y2; QDoubleSpinBox* m_z2;
};

#endif // CREATELINEDIALOG_H



