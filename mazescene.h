#ifndef MAZESCENE_H
#define MAZESCENE_H

#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include <QGraphicsTextItem>
#include <QPen>
#include <QBrush>
#include <QColor>
#include <QPainterPath>
#include <vector>
#include "core/maze.h"

// 地形颜色表
struct TerrainColors {
    static QColor getColor(int terrainId);
    static QString getName(int terrainId);
};

// 自定义迷宫单元格
class MazeCellItem : public QGraphicsRectItem {
public:
    MazeCellItem(int row, int col, qreal size, QGraphicsItem *parent = nullptr);
    void setAsWall();
    void setAsPath();
    void setAsTerrain(int terrainId);
    void setAsTerrainByCost(qreal ratio);  // ratio: 0=低消耗(绿) → 1=高消耗(红)
    void highlightAsEntry();
    void highlightAsExit();
    void highlightAsWaypoint();
    int row() const { return m_row; }
    int col() const { return m_col; }

private:
    int m_row;
    int m_col;
    qreal m_cellSize;
};

// 迷宫场景
class MazeScene : public QGraphicsScene {
    Q_OBJECT
public:
    explicit MazeScene(QObject *parent = nullptr);
    ~MazeScene();

    // 从 MazeData 重建整个场景
    void buildFromMaze(const MazeData *maze);

    // 清除路径相关的图形项
    void clearPaths();

    // 绘制单条路径
    void drawPath(const PathInfo *path, const QColor &color, qreal width = 3.0);

    // 绘制多条路径（不同颜色）
    void drawAllPaths(const PathInfo *allPaths, int pathCount);

    // 清除所有内容
    void clearAll();

    // 获取单元格大小
    qreal cellSize() const { return m_cellSize; }
    int rows() const { return m_rows; }
    int cols() const { return m_cols; }

signals:
    void statusMessage(const QString &msg);

private:
    void drawMarkers(const MazeData *maze);
    QColor pathColor(int index) const;

    std::vector<MazeCellItem*> m_cells;
    std::vector<QGraphicsItem*> m_markerItems;
    std::vector<QGraphicsItem*> m_pathItems;
    qreal m_cellSize;
    int m_rows;
    int m_cols;
};

#endif // MAZESCENE_H
