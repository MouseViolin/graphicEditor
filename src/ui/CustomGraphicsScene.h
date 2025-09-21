#ifndef CUSTOMGRAPHICSSCENE_H
#define CUSTOMGRAPHICSSCENE_H

#include <QGraphicsScene>
#include <QPainter>

class CustomGraphicsScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit CustomGraphicsScene(QObject* parent = nullptr);

    void setShowGrid(bool show) { m_showGrid = show; update(); }
    bool isShowingGrid() const { return m_showGrid; }

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    bool m_showGrid;
    static constexpr double GRID_SIZE = 50.0; // шаг сетки
};

#endif // CUSTOMGRAPHICSSCENE_H