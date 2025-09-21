#include "TransformMatrix.h"
#include <cmath>

TransformMatrix::TransformMatrix()
{
    // Инициализация единичной матрицей
    m_data[0][0] = 1.0; m_data[0][1] = 0.0; m_data[0][2] = 0.0;
    m_data[1][0] = 0.0; m_data[1][1] = 1.0; m_data[1][2] = 0.0;
    m_data[2][0] = 0.0; m_data[2][1] = 0.0; m_data[2][2] = 1.0;
}

TransformMatrix TransformMatrix::identity()
{
    return TransformMatrix();
}

TransformMatrix TransformMatrix::translation(double tx, double ty)
{
    TransformMatrix mat;
    mat.m_data[0][2] = tx;
    mat.m_data[1][2] = ty;
    return mat;
}

TransformMatrix TransformMatrix::rotation(double angleDegrees)
{
    double angleRad = angleDegrees * M_PI / 180.0;
    double cos_a = std::cos(angleRad);
    double sin_a = std::sin(angleRad);
    
    TransformMatrix mat;
    mat.m_data[0][0] = cos_a;  mat.m_data[0][1] = -sin_a;
    mat.m_data[1][0] = sin_a;  mat.m_data[1][1] = cos_a;
    return mat;
}

TransformMatrix TransformMatrix::scaling(double sx, double sy)
{
    TransformMatrix mat;
    mat.m_data[0][0] = sx;
    mat.m_data[1][1] = sy;
    return mat;
}

TransformMatrix TransformMatrix::operator*(const TransformMatrix& other) const
{
    TransformMatrix result;
    
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            result.m_data[i][j] = 0.0;
            for (int k = 0; k < 3; ++k) {
                result.m_data[i][j] += m_data[i][k] * other.m_data[k][j];
            }
        }
    }
    
    return result;
}

QPointF TransformMatrix::transform(const QPointF& point) const
{
    double x = m_data[0][0] * point.x() + m_data[0][1] * point.y() + m_data[0][2];
    double y = m_data[1][0] * point.x() + m_data[1][1] * point.y() + m_data[1][2];
    return QPointF(x, y);
}

QPointF TransformMatrix::inverseTransform(const QPointF& point) const
{
    TransformMatrix inv = inverse();
    return inv.transform(point);
}

void TransformMatrix::translate(double tx, double ty)
{
    TransformMatrix translationMat = translation(tx, ty);
    *this = *this * translationMat;
}

void TransformMatrix::rotate(double angleDegrees)
{
    TransformMatrix rotationMat = rotation(angleDegrees);
    *this = *this * rotationMat;
}

void TransformMatrix::scale(double sx, double sy)
{
    TransformMatrix scalingMat = scaling(sx, sy);
    *this = *this * scalingMat;
}

double TransformMatrix::determinant() const
{
    return m_data[0][0] * (m_data[1][1] * m_data[2][2] - m_data[1][2] * m_data[2][1]) -
           m_data[0][1] * (m_data[1][0] * m_data[2][2] - m_data[1][2] * m_data[2][0]) +
           m_data[0][2] * (m_data[1][0] * m_data[2][1] - m_data[1][1] * m_data[2][0]);
}

TransformMatrix TransformMatrix::inverse() const
{
    TransformMatrix result;
    double det = determinant();
    
    if (std::abs(det) < 1e-10) {
        qWarning() << "Matrix is singular, returning identity";
        return identity();
    }
    
    // Для аффинных матриц (где m_data[2][0] = m_data[2][1] = 0, m_data[2][2] = 1)
    result.m_data[0][0] = m_data[1][1] / det;
    result.m_data[0][1] = -m_data[0][1] / det;
    result.m_data[0][2] = (m_data[0][1] * m_data[1][2] - m_data[0][2] * m_data[1][1]) / det;
    
    result.m_data[1][0] = -m_data[1][0] / det;
    result.m_data[1][1] = m_data[0][0] / det;
    result.m_data[1][2] = (m_data[0][2] * m_data[1][0] - m_data[0][0] * m_data[1][2]) / det;
    
    result.m_data[2][0] = 0.0;
    result.m_data[2][1] = 0.0;
    result.m_data[2][2] = 1.0;
    
    return result;
}

void TransformMatrix::print(const QString& label) const
{
    if (!label.isEmpty()) {
        qDebug() << label;
    }
    qDebug() << QString("[%1 %2 %3]").arg(m_data[0][0], 0, 'f', 3)
                                .arg(m_data[0][1], 0, 'f', 3)
                                .arg(m_data[0][2], 0, 'f', 3);
    qDebug() << QString("[%1 %2 %3]").arg(m_data[1][0], 0, 'f', 3)
                                .arg(m_data[1][1], 0, 'f', 3)
                                .arg(m_data[1][2], 0, 'f', 3);
    qDebug() << QString("[%1 %2 %3]").arg(m_data[2][0], 0, 'f', 3)
                                .arg(m_data[2][1], 0, 'f', 3)
                                .arg(m_data[2][2], 0, 'f', 3);
}
