#pragma once

#include "drag_circle.h"
#include "user_type.h"
#include "shape.h"

#include <QGraphicsSceneMouseEvent>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QObject>
#include <QVector>
#include <QLineF>
#include <QtMath>
#include <QMenu>


namespace qgraph {

class Polyline : public ShapeT<QGraphicsPathItem>
{
public:
    enum {Type = toInt(qgraph::UserType::Polyline)};
    int type() const override {return Type;}

    Polyline(QGraphicsScene*, const QPointF&);
    ~Polyline();

    void setFrameScale(float newScale) override;
    void setRealSceneRect(const QRectF&);
    void updateHandlePosition();

    void addPoint(const QPointF&, QGraphicsScene*);

    void beginBulkLoad() { _loadingMode = true; }
    void endBulkLoad();

    void removePoint(QPointF position);
    void insertPoint(QPointF position);

    bool insertPointAtIndex(int index, const QPointF& scenePos);
    bool removePointAtIndex(int index);
    bool findInsertPointAt(const QPointF& scenePos,
                           int* pointIndex,
                           QPointF* point) const;

    void closePolyline();
    bool isClickOnAnyPoint(const QPointF& scenePos, int* idx = nullptr) const;
    void updatePath(); // Метод для обновления пути на основе позиций кругов
    void setPreviewPoint(const QPointF& scenePos);
    void clearPreviewPoint();

    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
    // Undo/Redo узлов в режиме рисования
    bool removeLastPointForce(bool callCallback = true);
    void setClosed(bool closed, bool callCallback = true);

    void handlePointDeletion(DragCircle* circle);

    enum class CloseMode
    {
        DoubleClick,              // 1) По двойному клику ЛКМ
        SingleClickOnFirstPoint,  // 2) По одинарному клику ЛКМ на нулевой точке
        CtrlModifier,             // 3) Через Ctrl
        KeyC,                     // 4) Нажатие 'C'
        KeyEnter                  // 5) Нажатие Enter
    };


    bool isClosed() const {return _isClosed;}

    static CloseMode globalCloseMode() {return _closeMode;}
    static void setGlobalCloseMode(CloseMode m) {_closeMode = m;}

    QVector<QPointF> points() const;
    void updatePointNumbers();
    QPointF findBestDirection(const QPointF& pointPos, const QPointF& initialDirection, int pointIndex);
    int countIntersections(const QLineF& testLine, int excludePointIndex);
    void applyNumberStyle(qreal fontSize, const QColor& textColor, const QColor& bgColor);
    void rotatePointsClockwise();
    void rotatePointsCounterClockwise();

    void renumberFromHandleClockwise(qgraph::DragCircle* start);
    void renumberFromHandleCounterClockwise(qgraph::DragCircle* start);

    void handleKeyPressEvent(QKeyEvent* event);
    void resumeFromHandle(qgraph::DragCircle* h);

    void togglePointNumbers(); // Локально по N
    void setGlobalPointNumbersVisible(bool visible);

    bool isPointNumbersVisible() const { return _pointNumbersVisible; }

    void toggleSelectionRect();
    bool isSelectionRectVisible() const { return _selectionRectVisible; }

    void setGlobalSelectionRectVisible(bool visible);

    void updateHandlesZValue();
    void raiseHandlesToTop() override;
    void moveToBack();

    // Сallback для уведомлений об изменениях
    void setModificationCallback(std::function<void()> callback);

    const QVector<DragCircle*>& circles() const { return _circles; }

    void replaceScenePoints(const QVector<QPointF>& scenePts, bool closed);


protected:
    // Переопределяем обработчик событий клавиатуры
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent* event) override;

    void hoverEnterEvent(QGraphicsSceneHoverEvent* event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent* event) override;

    int findClosestSegment(const QPointF& pos) const;
    void insertPointAtSegment(int segmentIndex, const QPointF& pos);

    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget = nullptr) override;

    QRectF boundingRect() const override;
    QPainterPath shape() const override;

    void updateConnections(); // Для обновления связей между точками
    void updateClosedState();
    void updatePointNumbersAfterReorder(); // Обновление номеров после изменения порядка

signals:
    void lineChanged(Polyline* line);
    void polylineModified();

private:
    void dragCircleMove(DragCircle* circle) override;
    void dragCircleRelease(DragCircle* circle) override;
    QColor selectionFillColor() const;
    void updateSelectionRect();

public:
    QVector<DragCircle*> _circles;
    bool _isClosed;

    bool _loadingMode = false;

    float _frameScale = 1.0;
    const qreal _minSegmentLength = 10.0; // Минимальная длина отрезка

    static CloseMode _closeMode;

    QColor _highlightColor = Qt::transparent; // Цвет выделения
    bool _hovered = false;
    QList<QGraphicsSimpleTextItem*> pointNumbers;
    QList<QGraphicsRectItem*> numberBackgrounds;
    qreal _numberFontSize = 10.0; // Размер шрифта по умолчанию
    QColor _numberColor = Qt::white;
    QColor _numberBgColor = QColor(0, 0, 0, 180);

    bool _pointNumbersVisible = false; // Видимости нумерации по N
    bool _globalPointNumbersVisible = false;
    QGraphicsRectItem* _selectionRect = nullptr;
    bool _selectionRectVisible = true;
    bool _globalSelectionRectVisible = true;

    bool _closeCallbackScheduled = false;

    std::function<void()> _modificationCallback; // Сallback для уведомлений

private:
    QPointF _previewPoint;
    bool _hasPreviewPoint = false;
};

} // namespace qgraph

