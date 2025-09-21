#include "CustomGraphicsScene.h"
#include <QPen>
#include <QBrush>

CustomGraphicsScene::CustomGraphicsScene(QObject* parent)
    : QGraphicsScene(parent), m_showGrid(false)
{
    // Белый фон по умолчанию
    setBackgroundBrush(Qt::white);
}

// Фон (можно оставить пустым, белый)
void CustomGraphicsScene::drawBackground(QPainter* painter, const QRectF& rect)
{
    QGraphicsScene::drawBackground(painter, rect);
}

// Сетка и оси (поверх объектов)
void CustomGraphicsScene::drawForeground(QPainter* painter, const QRectF& rect)
{
    if (!m_showGrid) return;

    painter->save();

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

    // Оси
    QPen axisPen(Qt::black);
    axisPen.setWidth(2);
    painter->setPen(axisPen);

    painter->drawLine(QLineF(0, rect.top(), 0, rect.bottom())); // Y
    painter->drawLine(QLineF(rect.left(), 0, rect.right(), 0)); // X

    painter->restore();
}