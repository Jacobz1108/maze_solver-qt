#include "pathanimator.h"
#include "mazescene.h"
#include <algorithm>

PathAnimator::PathAnimator(MazeScene *scene, QObject *parent)
    : QObject(parent)
    , m_scene(scene)
    , m_timer(new QTimer(this))
    , m_speedMs(20)
    , m_totalSteps(0)
    , m_drawnSteps(0)
{
    connect(m_timer, &QTimer::timeout, this, &PathAnimator::onTimerTick);
}

void PathAnimator::animatePath(const PathInfo *path, const QColor &color, int speedMs) {
    if (!path || path->stepCount < 1) return;

    stop();
    m_speedMs = speedMs;

    AnimData data;
    data.path = path;
    data.color = color;
    data.currentStep = 0;
    m_animPaths.append(data);

    m_totalSteps = 0;
    for (const auto &d : m_animPaths) {
        m_totalSteps = std::max(m_totalSteps, d.path->stepCount);
    }
    m_drawnSteps = 0;

    emit animationStarted();
    m_timer->start(m_speedMs);
}

void PathAnimator::animateAllPaths(const PathInfo *allPaths, int pathCount, int speedMs) {
    if (!allPaths || pathCount <= 0) return;

    stop();
    m_speedMs = speedMs;

    static const QColor pathColors[] = {
        QColor("#00bcd4"), QColor("#ffeb3b"), QColor("#e040fb"),
        QColor("#76ff03"), QColor("#ff6e40"), QColor("#40c4ff"),
        QColor("#ff4081"), QColor("#69f0ae"),
    };

    int displayCount = std::min(pathCount, 100);
    for (int i = 0; i < displayCount; i++) {
        AnimData data;
        data.path = &allPaths[i];
        data.color = pathColors[i % 8];
        data.currentStep = 0;
        m_animPaths.append(data);
    }

    m_totalSteps = 0;
    for (const auto &d : m_animPaths) {
        m_totalSteps = std::max(m_totalSteps, d.path->stepCount);
    }
    m_drawnSteps = 0;

    emit animationStarted();
    m_timer->start(m_speedMs);
}

bool PathAnimator::isRunning() const {
    return m_timer->isActive();
}

void PathAnimator::stop() {
    m_timer->stop();
    m_animPaths.clear();
    m_totalSteps = 0;
    m_drawnSteps = 0;
}

void PathAnimator::setSpeed(int msPerStep) {
    m_speedMs = std::max(1, msPerStep);
    if (m_timer->isActive()) {
        m_timer->setInterval(m_speedMs);
    }
}

void PathAnimator::onTimerTick() {
    if (m_animPaths.isEmpty() || !m_scene) {
        m_timer->stop();
        emit animationFinished();
        return;
    }

    bool allDone = true;
    int batchSize = std::max(1, m_totalSteps / 200); // 动态批处理

    for (auto &data : m_animPaths) {
        if (data.currentStep >= data.path->stepCount) continue;
        allDone = false;

        int endStep = std::min(data.currentStep + batchSize, data.path->stepCount);
        if (data.currentStep == 0) {
            // 首个点只标记不画线
            data.currentStep = std::max(1, endStep);
        } else {
            // 使用自定义方式逐段绘制
            QPainterPath painterPath;
            qreal halfCell = m_scene->cellSize() / 2.0;
            qreal startX = data.path->points[data.currentStep][1] * m_scene->cellSize() + halfCell;
            qreal startY = data.path->points[data.currentStep][0] * m_scene->cellSize() + halfCell;
            painterPath.moveTo(startX, startY);

            for (int i = data.currentStep + 1; i < endStep; i++) {
                qreal x = data.path->points[i][1] * m_scene->cellSize() + halfCell;
                qreal y = data.path->points[i][0] * m_scene->cellSize() + halfCell;
                painterPath.lineTo(x, y);
            }
            data.currentStep = endStep;
        }
    }

    m_drawnSteps++;

    if (allDone) {
        m_timer->stop();
        // 最终完整重绘所有路径
        m_scene->clearPaths();
        for (const auto &data : m_animPaths) {
            m_scene->drawPath(data.path, data.color, 2.5);
        }
        emit animationFinished();
    }
}
