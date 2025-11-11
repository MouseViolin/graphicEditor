#ifndef TRANSFORMSLIDERSDIALOG_H
#define TRANSFORMSLIDERSDIALOG_H

#include <QDialog>
#include <QVector>

class QSlider;
class QDoubleSpinBox;
class GraphicObject;

class TransformSlidersDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TransformSlidersDialog(const QVector<GraphicObject*>& targets, QWidget* parent = nullptr);
    double dx() const;
    double dy() const;
    double dz() const;

private slots:
    void onXChanged(double value);
    void onYChanged(double value);
    void onZChanged(double value);
    void onSliderX(int value);
    void onSliderY(int value);
    void onSliderZ(int value);

private:
    void apply(double x, double y, double z);
    QVector<GraphicObject*> m_targets;
    QSlider* m_sx; QSlider* m_sy; QSlider* m_sz;
    QDoubleSpinBox* m_dx; QDoubleSpinBox* m_dy; QDoubleSpinBox* m_dz;
};

#endif // TRANSFORMSLIDERSDIALOG_H


