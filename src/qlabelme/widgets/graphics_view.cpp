#include "qgraphics2/polyline.h"
#include "qgraphics2/line.h"
#include "graphics_view.h"
#include "main_window.h"

#include <QGraphicsLineItem>
#include <QPainter>
#include <QCursor>
#include <QEvent>

class GraphicsView::SegmentPreviewItem : public QObject, public QGraphicsLineItem
{
public:
    explicit SegmentPreviewItem(QGraphicsItem* parent)
        : QGraphicsLineItem(parent)
    {
        setAcceptedMouseButtons(Qt::NoButton);

        // Рисуем отрезок ниже дочерних узлов фигуры
        setZValue(-1.0);
    }

    QRectF boundingRect() const override
    {
        // Сохраняем область перерисовки с учетом толщины пера
        return QGraphicsLineItem::shape().controlPointRect();
    }

    QPainterPath shape() const override
    {
        // Исключаем предпросмотр из поиска элементов под курсором
        return QPainterPath();
    }
};

GraphicsView::GraphicsView(QWidget* parent) : QGraphicsView(parent)
{
}

bool GraphicsView::init(MainWindow* mw)
{
    _mw = mw;
    return true;
}

void GraphicsView::mouseMoveEvent(QMouseEvent* mouseEvent)
{
    if (_mw)
    {
        _mw->graphicsView_mouseMoveEvent(mouseEvent, this);
        if (mouseEvent->isAccepted())
            return;
    }
    QGraphicsView::mouseMoveEvent(mouseEvent);
}

void GraphicsView::mousePressEvent(QMouseEvent* mouseEvent)
{
    if (_mw)
    {
        _mw->graphicsView_mousePressEvent(mouseEvent, this);
        if (mouseEvent->isAccepted())
            return;
    }
    QGraphicsView::mousePressEvent(mouseEvent);
}

void GraphicsView::mouseReleaseEvent(QMouseEvent* mouseEvent)
{
    if (_mw)
    {
        _mw->graphicsView_mouseReleaseEvent(mouseEvent, this);
        if (mouseEvent->isAccepted())
            return;
    }
    QGraphicsView::mouseReleaseEvent(mouseEvent);
}

void GraphicsView::wheelEvent(QWheelEvent* wheelEvent)
{
    if (wheelEvent->modifiers() & Qt::ControlModifier)
    {
        // Получаем позицию курсора в координатах сцены
        QPointF scenePos = mapToScene(wheelEvent->position().toPoint());
        if (wheelEvent->angleDelta().y() > 0)
        {
            scale(1.1, 1.1);
        }
        else
        {
            scale(1.0 / 1.1, 1.0 / 1.1);
        }
        // Сбрасываем вид, чтобы курсор оставался на одной и той же позиции в сцене
        this->centerOn(scenePos);
        // Указываем, что событие обработано
        wheelEvent->accept();
    }
    QGraphicsView::wheelEvent(wheelEvent);
}

void GraphicsView::setSegmentPreview(QGraphicsItem* shape,
                                     const QLineF& line,
                                     const QPen& pen)
{
    qgraph::Polyline* polyline = dynamic_cast<qgraph::Polyline*>(shape);
    qgraph::Line* currentLine = dynamic_cast<qgraph::Line*>(shape);

    if (line.isNull() && !polyline && !currentLine)
    {
        clearSegmentPreview();
        return;
    }

    if (!_segmentPreview || _segmentPreview->parentItem() != shape)
    {
        clearSegmentPreview();
        _segmentPreview = new SegmentPreviewItem(shape);
    }

    _segmentPreview->setPen(pen);
    _segmentPreview->setLine(line);

    // Обновляем динамическую заливку
    if (polyline)
        polyline->setPreviewPoint(shape->mapToScene(line.p2()));
    else if (currentLine)
        currentLine->setPreviewPoint(shape->mapToScene(line.p2()));
}

void GraphicsView::clearSegmentPreview()
{
    if (!_segmentPreview)
        return;

    QGraphicsItem* shape = _segmentPreview->parentItem();

    if (qgraph::Polyline* polyline = dynamic_cast<qgraph::Polyline*>(shape))
        polyline->clearPreviewPoint();
    else if (qgraph::Line* line = dynamic_cast<qgraph::Line*>(shape))
        line->clearPreviewPoint();

    delete _segmentPreview.data();
}

void GraphicsView::setDrawingCrosshair(bool enabled,
                                      const QRectF& imageRect,
                                      const QColor& color)
{
    if (_drawingCrosshairEnabled == enabled
        && _drawingCrosshairImageRect == imageRect
        && _drawingCrosshairColor == color)
    {
        return;
    }

    _drawingCrosshairEnabled = enabled;
    _drawingCrosshairImageRect = imageRect;
    _drawingCrosshairColor = color;

    viewport()->update();
}

bool GraphicsView::viewportEvent(QEvent* event)
{
    if (_drawingCrosshairEnabled)
    {
        switch (event->type())
        {
            case QEvent::MouseMove:
            case QEvent::Enter:
            case QEvent::Leave:
                viewport()->update();
                break;

            default:
                break;
        }
    }
    return QGraphicsView::viewportEvent(event);
}

void GraphicsView::drawForeground(QPainter* painter, const QRectF& rect)
{
    QGraphicsView::drawForeground(painter, rect);

    if (!_drawingCrosshairEnabled || !viewport()->underMouse())
        return;

    const QPoint viewPos = viewport()->mapFromGlobal(QCursor::pos());
    if (!viewport()->rect().contains(viewPos))
        return;

    const QPointF scenePos = mapToScene(viewPos);

    // За пределами изображения прицел не показываем
    if (!_drawingCrosshairImageRect.contains(scenePos))
        return;

    painter->save();
    painter->setClipRect(_drawingCrosshairImageRect, Qt::IntersectClip);
    painter->setRenderHint(QPainter::Antialiasing, false);

    QPen pen(_drawingCrosshairColor);
    pen.setWidthF(1.0);
    pen.setCosmetic(true);
    painter->setPen(pen);

    const QRectF visibleRect = rect.intersected(_drawingCrosshairImageRect);

    painter->drawLine(QPointF(visibleRect.left(), scenePos.y()),
                      QPointF(visibleRect.right(), scenePos.y()));

    painter->drawLine(QPointF(scenePos.x(), visibleRect.top()),
                      QPointF(scenePos.x(), visibleRect.bottom()));

    painter->restore();
}
