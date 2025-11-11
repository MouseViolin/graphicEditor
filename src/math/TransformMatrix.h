#ifndef TRANSFORMMATRIX_H
#define TRANSFORMMATRIX_H

#include <QPointF>
#include <QVector3D>
#include <QMatrix4x4>
#include <QDebug>

/**
 * @brief Класс для работы с матрицами трансформации 4x4 для 3D
 * 
 * Использует однородные координаты для аффинных преобразований в 3D:
 * [m00 m01 m02 m03]   [x]   [x']
 * [m10 m11 m12 m13] * [y] = [y']
 * [m20 m21 m22 m23]   [z]   [z']
 * [0   0   0   1  ]   [1]   [1 ]
 */
class TransformMatrix
{
public:
    TransformMatrix();
    
    // Статические методы создания базовых трансформаций
    static TransformMatrix identity();
    static TransformMatrix translation(double tx, double ty, double tz = 0.0);
    static TransformMatrix translation3D(const QVector3D& v);
    static TransformMatrix rotationX(double angleDegrees);
    static TransformMatrix rotationY(double angleDegrees);
    static TransformMatrix rotationZ(double angleDegrees);
    static TransformMatrix rotationEuler(double angleXDeg, double angleYDeg, double angleZDeg);
    static TransformMatrix scaling(double sx, double sy, double sz = 1.0);
    static TransformMatrix scaling3D(const QVector3D& v);
    // Проекции
    static TransformMatrix orthographic();
    static TransformMatrix trimetric(double angleXDeg, double angleYDeg, double angleZDeg = 0.0);
    
    // Операции с матрицами
    TransformMatrix operator*(const TransformMatrix& other) const;
    
    // 2D трансформации (для обратной совместимости)
    QPointF transform(const QPointF& point) const;
    QPointF inverseTransform(const QPointF& point) const;
    
    // 3D трансформации
    QVector3D transform(const QVector3D& point) const;
    QVector3D inverseTransform(const QVector3D& point) const;
    QPointF project2D(const QVector3D& point) const; // применяет матрицу и возвращает 2D (x,y)
    
    // Применение трансформаций (2D для совместимости)
    void translate(double tx, double ty);
    void rotate(double angleDegrees);
    void scale(double sx, double sy);
    
    // 3D трансформации
    void translate3D(const QVector3D& v);
    void rotate3D(const QVector3D& axis, double angleDegrees);
    void scale3D(const QVector3D& v);
    
    // Отладочная информация
    void print(const QString& label = QString()) const;
    
    // Получение элементов матрицы
    double get(int row, int col) const { return m_data[row][col]; }
    void set(int row, int col, double value) { m_data[row][col] = value; }
    
    // Получение матрицы в виде QMatrix4x4 (для Qt 3D)
    QMatrix4x4 toMatrix4x4() const;

private:
    double m_data[4][4];
    
    // Вспомогательные методы
    double determinant() const;
    TransformMatrix inverse() const;
};

#endif // TRANSFORMMATRIX_H
