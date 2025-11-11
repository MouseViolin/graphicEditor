#ifndef SCALEDIALOG_H
#define SCALEDIALOG_H

#include <QDialog>

class QDoubleSpinBox;
class QComboBox;

class ScaleDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ScaleDialog(QWidget* parent = nullptr);
    double sx() const; double sy() const; double sz() const;
    enum class Center { Origin, ObjectCenter, Custom };
    Center centerMode() const;
    double cx() const; double cy() const; double cz() const;

private:
    QDoubleSpinBox* m_sx; QDoubleSpinBox* m_sy; QDoubleSpinBox* m_sz;
    QComboBox* m_center;
    QDoubleSpinBox* m_cx; QDoubleSpinBox* m_cy; QDoubleSpinBox* m_cz;
};

#endif // SCALEDIALOG_H



