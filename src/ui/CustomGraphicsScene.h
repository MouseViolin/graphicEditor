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

    // Rubber-band selection API
    void setSelectionRect(const QRectF& rect, bool visible) { m_selectionRect = rect; m_showSelectionRect = visible; update(); }
    void clearSelectionRect() { m_showSelectionRect = false; update(); }
    bool isSelectionRectVisible() const { return m_showSelectionRect; }
    QRectF selectionRect() const { return m_selectionRect; }

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    bool m_showGrid;
    static constexpr double GRID_SIZE = 50.0; // шаг сетки
    bool m_showSelectionRect = false;
    QRectF m_selectionRect;
};

#endif // CUSTOMGRAPHICSSCENE_H