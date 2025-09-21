#include "CustomGraphicsScene.h"
#include <QPainter>
#include <QPen>

CustomGraphicsScene::CustomGraphicsScene(QObject* parent)
    : QGraphicsScene(parent)
    , m_showGrid(false)
{
}

void CustomGraphicsScene::setShowGrid(bool show)
{
    if (m_showGrid != show) {
        m_showGrid = show;
        update();
    }
}

void CustomGraphicsScene::drawBackground(QPainter* painter, const QRectF& rect)
{
    // Вызываем базовую реализацию для отрисовки фона
    QGraphicsScene::drawBackground(painter, rect);
    
    if (!m_showGrid) return;
    
    painter->save();
    
    // Рисуем координатную сетку
    painter->setPen(QPen(Qt::lightGray, 1, Qt::DotLine));
    
    // Вертикальные линии
    qreal left = int(rect.left()) - (int(rect.left()) % int(GRID_SIZE));
    for (qreal x = left; x < rect.right(); x += GRID_SIZE) {
        painter->drawLine(QLineF(x, rect.top(), x, rect.bottom()));
    }
    
    // Горизонтальные линии
    qreal top = int(rect.top()) - (int(rect.top()) % int(GRID_SIZE));
    for (qreal y = top; y < rect.bottom(); y += GRID_SIZE) {
        painter->drawLine(QLineF(rect.left(), y, rect.right(), y));
    }
    
    // Рисуем оси координат
    painter->setPen(QPen(Qt::black, 2));
    painter->drawLine(QLineF(0, rect.top(), 0, rect.bottom())); // ось Y
    painter->drawLine(QLineF(rect.left(), 0, rect.right(), 0)); // ось X
    
    painter->restore();
}
