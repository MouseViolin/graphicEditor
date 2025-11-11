#include "CustomGraphicsScene.h"
#include <QPen>
#include <QBrush>

CustomGraphicsScene::CustomGraphicsScene(QObject* parent)
    : QGraphicsScene(parent), m_showGrid(false), m_showAxes(true)
{
    // Белый фон по умолчанию
    setBackgroundBrush(Qt::white);
    // По умолчанию включаем тримерическую проекцию (например, X=25°, Y=15°)
    m_projection = TransformMatrix::trimetric(25.0, 15.0, 0.0);
}

// Фон (можно оставить пустым, белый)
void CustomGraphicsScene::drawBackground(QPainter* painter, const QRectF& rect)
{
    QGraphicsScene::drawBackground(painter, rect);
}

// Сетка/оси и прямоугольник выделения
void CustomGraphicsScene::drawForeground(QPainter* painter, const QRectF& rect)
{
    painter->save();
    
    // Рисуем оси всегда (теперь под 3D-проекцией)
    if (m_showAxes) {
        QPointF origin = project(QVector3D(0,0,0));

        // Ось X (красная) — из проекции
        QPen xAxisPen(Qt::red); xAxisPen.setWidth(3);
        painter->setPen(xAxisPen);
        QPointF xEnd = project(QVector3D(AXES_LENGTH, 0, 0));
        painter->drawLine(QLineF(origin, xEnd));
        painter->drawText(xEnd + QPointF(5, -5), "X");

        // Ось Y (зеленая)
        QPen yAxisPen(Qt::green); yAxisPen.setWidth(3);
        painter->setPen(yAxisPen);
        QPointF yEnd = project(QVector3D(0, AXES_LENGTH, 0));
        painter->drawLine(QLineF(origin, yEnd));
        painter->drawText(yEnd + QPointF(5, 15), "Y");

        // Ось Z (синяя)
        QPen zAxisPen(Qt::blue); zAxisPen.setWidth(3);
        painter->setPen(zAxisPen);
        QPointF zEnd = project(QVector3D(0, 0, AXES_LENGTH));
        painter->drawLine(QLineF(origin, zEnd));
        painter->drawText(zEnd + QPointF(-20, -10), "Z");
    }
    
    if (m_showGrid) {
        // Светло-серая пунктирная сетка
        QPen gridPen(Qt::lightGray);
        gridPen.setStyle(Qt::DotLine);
        painter->setPen(gridPen);

        // Вертикальные линии
        qreal left = int(rect.left()) - (int(rect.left()) % int(GRID_SIZE));
        for (qreal x = left; x < rect.right(); x += GRID_SIZE)
            painter->drawLine(QLineF(x, rect.top(), x, rect.bottom()));

        // Горизонтальные линии
        qreal top = int(rect.top()) - (int(rect.top()) % int(GRID_SIZE));
        for (qreal y = top; y < rect.bottom(); y += GRID_SIZE)
            painter->drawLine(QLineF(rect.left(), y, rect.right(), y));
    }

    painter->restore();

    if (m_showSelectionRect) {
        painter->save();
        QPen pen(Qt::blue);
        pen.setStyle(Qt::DashLine);
        painter->setPen(pen);
        QColor fill(100, 149, 237, 40); // light translucent
        painter->setBrush(fill);
        painter->drawRect(m_selectionRect.normalized());
        painter->restore();
    }
}