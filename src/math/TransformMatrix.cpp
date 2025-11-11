#include "TransformMatrix.h"
#include <cmath>
#include <QMatrix4x4>

TransformMatrix::TransformMatrix()
{
    // Инициализация единичной матрицей 4x4
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            m_data[i][j] = (i == j) ? 1.0 : 0.0;
        }
    }
}

TransformMatrix TransformMatrix::identity()
{
    return TransformMatrix();
}

TransformMatrix TransformMatrix::translation(double tx, double ty, double tz)
{
    TransformMatrix mat;
    mat.m_data[0][3] = tx;
    mat.m_data[1][3] = ty;
    mat.m_data[2][3] = tz;
    return mat;
}

TransformMatrix TransformMatrix::translation3D(const QVector3D& v)
{
    return translation(v.x(), v.y(), v.z());
}

TransformMatrix TransformMatrix::rotationX(double angleDegrees)
{
    double angleRad = angleDegrees * M_PI / 180.0;
    double cos_a = std::cos(angleRad);
    double sin_a = std::sin(angleRad);
    
    TransformMatrix mat;
    mat.m_data[1][1] = cos_a;   mat.m_data[1][2] = -sin_a;
    mat.m_data[2][1] = sin_a;  mat.m_data[2][2] = cos_a;
    return mat;
}

TransformMatrix TransformMatrix::rotationY(double angleDegrees)
{
    double angleRad = angleDegrees * M_PI / 180.0;
    double cos_a = std::cos(angleRad);
    double sin_a = std::sin(angleRad);
    
    TransformMatrix mat;
    mat.m_data[0][0] = cos_a;  mat.m_data[0][2] = sin_a;
    mat.m_data[2][0] = -sin_a; mat.m_data[2][2] = cos_a;
    return mat;
}

TransformMatrix TransformMatrix::rotationZ(double angleDegrees)
{
    double angleRad = angleDegrees * M_PI / 180.0;
    double cos_a = std::cos(angleRad);
    double sin_a = std::sin(angleRad);
    
    TransformMatrix mat;
    mat.m_data[0][0] = cos_a;  mat.m_data[0][1] = -sin_a;
    mat.m_data[1][0] = sin_a;  mat.m_data[1][1] = cos_a;
    return mat;
}

TransformMatrix TransformMatrix::rotationEuler(double angleXDeg, double angleYDeg, double angleZDeg)
{
    // ZYX order (first rotate around Z, then Y, then X) - common for camera/view rotations
    return rotationX(angleXDeg) * rotationY(angleYDeg) * rotationZ(angleZDeg);
}

TransformMatrix TransformMatrix::scaling(double sx, double sy, double sz)
{
    TransformMatrix mat;
    mat.m_data[0][0] = sx;
    mat.m_data[1][1] = sy;
    mat.m_data[2][2] = sz;
    return mat;
}

TransformMatrix TransformMatrix::scaling3D(const QVector3D& v)
{
    return scaling(v.x(), v.y(), v.z());
}

TransformMatrix TransformMatrix::orthographic()
{
    // Простая ортографическая проекция: пропускаем x,y, гасим z
    TransformMatrix mat;
    mat.m_data[2][2] = 0.0;
    return mat;
}

TransformMatrix TransformMatrix::trimetric(double angleXDeg, double angleYDeg, double angleZDeg)
{
    // Тримерическая: произвольные несоответствующие углы наклона осей
    // Реализуем как поворот сцены и ортографическая проекция
    TransformMatrix rot = rotationEuler(angleXDeg, angleYDeg, angleZDeg);
    TransformMatrix proj = orthographic();
    return proj * rot;
}

TransformMatrix TransformMatrix::operator*(const TransformMatrix& other) const
{
    TransformMatrix result;
    
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            result.m_data[i][j] = 0.0;
            for (int k = 0; k < 4; ++k) {
                result.m_data[i][j] += m_data[i][k] * other.m_data[k][j];
            }
        }
    }
    
    return result;
}

// 2D трансформации (для обратной совместимости)
QPointF TransformMatrix::transform(const QPointF& point) const
{
    double x = m_data[0][0] * point.x() + m_data[0][1] * point.y() + m_data[0][3];
    double y = m_data[1][0] * point.x() + m_data[1][1] * point.y() + m_data[1][3];
    return QPointF(x, y);
}

QPointF TransformMatrix::inverseTransform(const QPointF& point) const
{
    TransformMatrix inv = inverse();
    return inv.transform(point);
}

// 3D трансформации
QVector3D TransformMatrix::transform(const QVector3D& point) const
{
    double x = m_data[0][0] * point.x() + m_data[0][1] * point.y() + m_data[0][2] * point.z() + m_data[0][3];
    double y = m_data[1][0] * point.x() + m_data[1][1] * point.y() + m_data[1][2] * point.z() + m_data[1][3];
    double z = m_data[2][0] * point.x() + m_data[2][1] * point.y() + m_data[2][2] * point.z() + m_data[2][3];
    return QVector3D(x, y, z);
}

QVector3D TransformMatrix::inverseTransform(const QVector3D& point) const
{
    TransformMatrix inv = inverse();
    return inv.transform(point);
}

QPointF TransformMatrix::project2D(const QVector3D& point) const
{
    // Интерпретируем матрицу как полную 4x4, умножаем на [x y z 1]^T
    double x = m_data[0][0] * point.x() + m_data[0][1] * point.y() + m_data[0][2] * point.z() + m_data[0][3];
    double y = m_data[1][0] * point.x() + m_data[1][1] * point.y() + m_data[1][2] * point.z() + m_data[1][3];
    // Игнорируем z и w (ортографическая)
    return QPointF(x, y);
}

void TransformMatrix::translate(double tx, double ty)
{
    translate3D(QVector3D(tx, ty, 0));
}

void TransformMatrix::rotate(double angleDegrees)
{
    *this = *this * rotationZ(angleDegrees);
}

void TransformMatrix::scale(double sx, double sy)
{
    scale3D(QVector3D(sx, sy, 1.0));
}

void TransformMatrix::translate3D(const QVector3D& v)
{
    TransformMatrix translationMat = translation3D(v);
    *this = *this * translationMat;
}

void TransformMatrix::rotate3D(const QVector3D& axis, double angleDegrees)
{
    // Упрощенная версия - можно расширить позже
    // Здесь делаем поворот вокруг оси Z
    rotate(angleDegrees);
}

void TransformMatrix::scale3D(const QVector3D& v)
{
    TransformMatrix scalingMat = scaling3D(v);
    *this = *this * scalingMat;
}

QMatrix4x4 TransformMatrix::toMatrix4x4() const
{
    QMatrix4x4 mat;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            mat(i, j) = m_data[i][j];
        }
    }
    return mat;
}

double TransformMatrix::determinant() const
{
    // 4x4 determinant calculation
    double det = 0.0;
    
    // Разложение по первой строке
    for (int j = 0; j < 4; ++j) {
        double cofactor = 0.0;
        
        // Вычисляем минор для элемента m_data[0][j]
        QMatrix4x4 minor;
        for (int row = 1; row < 4; ++row) {
            int col = 0;
            for (int k = 0; k < 4; ++k) {
                if (k != j) {
                    minor(col / 3, col % 3) = m_data[row][k];
                    col++;
                }
            }
        }
        
        det += m_data[0][j] * (j % 2 == 0 ? 1 : -1) * cofactor;
    }
    
    return det;
}

TransformMatrix TransformMatrix::inverse() const
{
    TransformMatrix result;
    QMatrix4x4 qmat = toMatrix4x4();
    QMatrix4x4 inv = qmat.inverted();
    
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            result.m_data[i][j] = inv(i, j);
        }
    }
    
    return result;
}

void TransformMatrix::print(const QString& label) const
{
    if (!label.isEmpty()) {
        qDebug() << label;
    }
    for (int i = 0; i < 4; ++i) {
        qDebug() << QString("[%1 %2 %3 %4]")
                    .arg(m_data[i][0], 0, 'f', 3)
                    .arg(m_data[i][1], 0, 'f', 3)
                    .arg(m_data[i][2], 0, 'f', 3)
                    .arg(m_data[i][3], 0, 'f', 3);
    }
}
