#ifndef CREATEPOINTDIALOG_H
#define CREATEPOINTDIALOG_H

#include <QDialog>

class QDoubleSpinBox;

class CreatePointDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CreatePointDialog(QWidget* parent = nullptr);
    double x() const;
    double y() const;
    double z() const;

private:
    QDoubleSpinBox* m_x;
    QDoubleSpinBox* m_y;
    QDoubleSpinBox* m_z;
};

#endif // CREATEPOINTDIALOG_H



