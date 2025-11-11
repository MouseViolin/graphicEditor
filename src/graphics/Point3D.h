#ifndef POINT3D_H
#define POINT3D_H

#include <QVector3D>
#include <QPointF>

/**
 * @brief Класс для работы с 3D точками
 * 
 * Используется вместо QPointF для поддержки координаты Z
 */
class Point3D
{
public:
    Point3D() : m_x(0.0), m_y(0.0), m_z(0.0) {}
    Point3D(double x, double y, double z = 0.0) : m_x(x), m_y(y), m_z(z) {}
    Point3D(const QPointF& point) : m_x(point.x()), m_y(point.y()), m_z(0.0) {}
    Point3D(const QVector3D& v) : m_x(v.x()), m_y(v.y()), m_z(v.z()) {}
    
    // Геттеры
    double x() const { return m_x; }
    double y() const { return m_y; }
    double z() const { return m_z; }
    
    // Сеттеры
    void setX(double x) { m_x = x; }
    void setY(double y) { m_y = y; }
    void setZ(double z) { m_z = z; }
    
    // Преобразование в QPointF (2D проекция)
    QPointF toPointF() const { return QPointF(m_x, m_y); }
    
    // Преобразование в QVector3D
    QVector3D toVector3D() const { return QVector3D(m_x, m_y, m_z); }
    
    // Операторы
    Point3D operator+(const Point3D& other) const {
        return Point3D(m_x + other.m_x, m_y + other.m_y, m_z + other.m_z);
    }
    
    Point3D operator-(const Point3D& other) const {
        return Point3D(m_x - other.m_x, m_y - other.m_y, m_z - other.m_z);
    }
    
    Point3D operator*(double scalar) const {
        return Point3D(m_x * scalar, m_y * scalar, m_z * scalar);
    }
    
    bool operator==(const Point3D& other) const {
        return m_x == other.m_x && m_y == other.m_y && m_z == other.m_z;
    }
    
private:
    double m_x, m_y, m_z;
};

#endif // POINT3D_H


