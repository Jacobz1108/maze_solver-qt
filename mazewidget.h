#ifndef MAZEWIDGET_H
#define MAZEWIDGET_H

#include <QGraphicsView>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPointF>

class MazeScene;

class MazeWidget : public QGraphicsView {
    Q_OBJECT
public:
    explicit MazeWidget(QWidget *parent = nullptr);

    void setMazeScene(MazeScene *scene);
    void fitInView();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    bool m_isPanning;
    QPoint m_lastPanPoint;
};

#endif // MAZEWIDGET_H
