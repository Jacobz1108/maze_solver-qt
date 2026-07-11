#ifndef PATHANIMATOR_H
#define PATHANIMATOR_H

#include <QObject>
#include <QTimer>
#include <QColor>
#include <QVector>
#include <QPair>
#include "core/maze.h"

class MazeScene;

class PathAnimator : public QObject {
    Q_OBJECT
public:
    explicit PathAnimator(MazeScene *scene, QObject *parent = nullptr);

    // 开始动画绘制路径
    void animatePath(const PathInfo *path, const QColor &color, int speedMs = 20);

    // 同时动画多条路径
    void animateAllPaths(const PathInfo *allPaths, int pathCount, int speedMs = 15);

    // 是否正在动画中
    bool isRunning() const;

    // 停止动画
    void stop();

    // 设置动画速度 (ms per step)
    void setSpeed(int msPerStep);

signals:
    void animationStarted();
    void animationFinished();
    void stepCompleted(int currentStep, int totalSteps);

private slots:
    void onTimerTick();

private:
    MazeScene *m_scene;
    QTimer *m_timer;

    struct AnimData {
        const PathInfo *path;
        QColor color;
        int currentStep;
    };

    QVector<AnimData> m_animPaths;
    int m_speedMs;
    int m_totalSteps;
    int m_drawnSteps;
};

#endif // PATHANIMATOR_H
