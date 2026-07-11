#include "mazewidget.h"
#include "mazescene.h"
#include <QScrollBar>

MazeWidget::MazeWidget(QWidget *parent)
    : QGraphicsView(parent)
    , m_isPanning(false)
{
    // 视图设置
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 视口设置
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);

    // 外观
    setFrameStyle(QFrame::NoFrame);
    setBackgroundBrush(QBrush(QColor("#1e1e1e")));

    // 滚动条策略
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    // 拖拽模式
    setDragMode(QGraphicsView::NoDrag);
    setInteractive(true);

    // 鼠标追踪
    setMouseTracking(true);
}

void MazeWidget::setMazeScene(MazeScene *scene) {
    setScene(scene);
    fitInView();
}

void MazeWidget::fitInView() {
    if (scene()) {
        QRectF bounds = scene()->sceneRect();
        // 加一点边距
        bounds.adjust(-10, -10, 10, 10);
        QGraphicsView::fitInView(bounds, Qt::KeepAspectRatio);
    }
}

void MazeWidget::wheelEvent(QWheelEvent *event) {
    // 滚轮缩放
    const double scaleFactor = 1.15;
    if (event->angleDelta().y() > 0) {
        // 放大
        if (transform().m11() < 5.0) {
            scale(scaleFactor, scaleFactor);
        }
    } else {
        // 缩小
        if (transform().m11() > 0.2) {
            scale(1.0 / scaleFactor, 1.0 / scaleFactor);
        }
    }
    event->accept();
}

void MazeWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton ||
        (event->button() == Qt::LeftButton && event->modifiers() & Qt::ControlModifier)) {
        m_isPanning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QGraphicsView::mousePressEvent(event);
}

void MazeWidget::mouseMoveEvent(QMouseEvent *event) {
    if (m_isPanning) {
        QPoint delta = event->pos() - m_lastPanPoint;
        m_lastPanPoint = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        event->accept();
        return;
    }
    QGraphicsView::mouseMoveEvent(event);
}

void MazeWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (m_isPanning) {
        m_isPanning = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}
