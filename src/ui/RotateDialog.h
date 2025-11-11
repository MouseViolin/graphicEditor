#ifndef ROTATEDIALOG_H
#define ROTATEDIALOG_H

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QSlider;

class RotateDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RotateDialog(QWidget* parent = nullptr);
    // Parameters
    double angleDeg() const; // -180..180
    char axis() const;       // 'X','Y','Z'
    enum class Center { Origin, ObjectCenter, Custom };
    Center centerMode() const;
    double cx() const; double cy() const; double cz() const;

private slots:
    void onSliderChanged(int v);
    void onAngleChanged(double v);

private:
    QComboBox* m_axis;
    QSlider* m_slider;
    QDoubleSpinBox* m_angle;
    QComboBox* m_center;
    QDoubleSpinBox* m_cx; QDoubleSpinBox* m_cy; QDoubleSpinBox* m_cz;
};

#endif // ROTATEDIALOG_H



