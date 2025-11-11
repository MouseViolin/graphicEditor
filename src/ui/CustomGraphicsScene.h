#ifndef CUSTOMGRAPHICSSCENE_H
#define CUSTOMGRAPHICSSCENE_H

#include <QGraphicsScene>
#include <QPainter>
#include "../math/TransformMatrix.h"

class CustomGraphicsScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit CustomGraphicsScene(QObject* parent = nullptr);
    // Проекция 3D->2D
    void setProjection(const TransformMatrix& projection) { m_projection = projection; update(); }
    const TransformMatrix& projection() const { return m_projection; }
    QPointF project(const QVector3D& p) const { return m_projection.project2D(p); }

    void setShowGrid(bool show) { m_showGrid = show; update(); }
    bool isShowingGrid() const { return m_showGrid; }
    
    void setShowAxes(bool show) { m_showAxes = show; update(); }
    bool isShowingAxes() const { return m_showAxes; }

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
    bool m_showAxes;
    static constexpr double GRID_SIZE = 50.0; // шаг сетки
    static constexpr double AXES_LENGTH = 100.0; // длина осей
    bool m_showSelectionRect = false;
    QRectF m_selectionRect;
    TransformMatrix m_projection;
};

#endif // CUSTOMGRAPHICSSCENE_H