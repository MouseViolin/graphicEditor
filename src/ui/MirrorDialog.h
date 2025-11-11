#ifndef MIRRORDIALOG_H
#define MIRRORDIALOG_H

#include <QDialog>

class QComboBox;
class QCheckBox;
class QDoubleSpinBox;

class MirrorDialog : public QDialog
{
    Q_OBJECT
public:
    explicit MirrorDialog(QWidget* parent = nullptr);

    enum class Mode { Plane, Axis, Origin, CustomDiagonal };
    Mode mode() const;
    // For Plane/Axis: which axis 'X','Y','Z'
    char axis() const;
    // For CustomDiagonal: which components to invert
    bool invertX() const; bool invertY() const; bool invertZ() const;

    enum class Center { Origin, ObjectCenter, Custom };
    Center centerMode() const;
    double cx() const; double cy() const; double cz() const;

private:
    QComboBox* m_mode;
    QComboBox* m_axis;
    QCheckBox* m_invX; QCheckBox* m_invY; QCheckBox* m_invZ;
    QComboBox* m_center;
    QDoubleSpinBox* m_cx; QDoubleSpinBox* m_cy; QDoubleSpinBox* m_cz;
};

#endif // MIRRORDIALOG_H

