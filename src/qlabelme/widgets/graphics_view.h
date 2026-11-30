#pragma once

#include <QGraphicsView>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPointer>
#include <QColor>
#include <QLineF>
#include <QPen>

class MainWindow;

class GraphicsView : public QGraphicsView
{
public:
    explicit GraphicsView(QWidget* parent = nullptr);

    bool init(MainWindow*);

    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;

    void setSegmentPreview(QGraphicsItem* shape, const QLineF& line, const QPen& pen);
    void clearSegmentPreview();

    void setDrawingCrosshair(bool enabled,
                            const QRectF& imageRect,
                            const QColor& color);

protected:
    bool viewportEvent(QEvent* event) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    Q_OBJECT

    MainWindow* _mw = {nullptr};

    class SegmentPreviewItem;
    QPointer<SegmentPreviewItem> _segmentPreview;

    bool _drawingCrosshairEnabled = {false};
    QRectF _drawingCrosshairImageRect;
    QColor _drawingCrosshairColor;
};
