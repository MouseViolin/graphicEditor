#ifndef TRANSFORMMATRIX_H
#define TRANSFORMMATRIX_H

#include <QPointF>
#include <QDebug>

/**
 * @brief Класс для работы с матрицами трансформации 3x3
 * 
 * Использует однородные координаты для аффинных преобразований:
 * [m00 m01 m02]   [x]   [x']
 * [m10 m11 m12] * [y] = [y']
 * [0   0   1  ]   [1]   [1 ]
 */
class TransformMatrix
{
public:
    TransformMatrix();
    
    // Статические методы создания базовых трансформаций
    static TransformMatrix identity();
    static TransformMatrix translation(double tx, double ty);
    static TransformMatrix rotation(double angleDegrees);
    static TransformMatrix scaling(double sx, double sy);
    
    // Операции с матрицами
    TransformMatrix operator*(const TransformMatrix& other) const;
    QPointF transform(const QPointF& point) const;
    QPointF inverseTransform(const QPointF& point) const;
    
    // Применение трансформаций
    void translate(double tx, double ty);
    void rotate(double angleDegrees);
    void scale(double sx, double sy);
    
    // Отладочная информация
    void print(const QString& label = QString()) const;
    
    // Получение элементов матрицы
    double get(int row, int col) const { return m_data[row][col]; }
    void set(int row, int col, double value) { m_data[row][col] = value; }

private:
    double m_data[3][3];
    
    // Вспомогательные методы
    double determinant() const;
    TransformMatrix inverse() const;
};

#endif // TRANSFORMMATRIX_H
