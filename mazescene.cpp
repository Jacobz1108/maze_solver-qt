#include "mazescene.h"
#include <QFont>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>
#include <cmath>
#include <algorithm>

// ==================== TerrainColors ====================
// 地形ID与文件格式对齐（maze.c中定义）：
//   0=草地, 1=泥沼, 2=水面, 3=岩石, 4=沙地
// 颜色按照真实世界地形特征定义

QColor TerrainColors::getColor(int terrainId) {
    static const QColor colors[] = {
        QColor("#7cb342"),  // 0: 草地  - 草绿色 (grassland)
        QColor("#6d4c41"),  // 1: 泥沼  - 泥泞深棕 (marsh)
        QColor("#1e88e5"),  // 2: 水面  - 清澈蓝色 (water)
        QColor("#607d8b"),  // 3: 岩石  - 蓝灰色 (rock)
        QColor("#f4b940"),  // 4: 沙地  - 沙土黄色 (sand)
        QColor("#8d6e63"),  // 5: 预留
        QColor("#ab47bc"),  // 6: 预留
        QColor("#26a69a"),  // 7: 预留
        QColor("#ef5350"),  // 8: 预留
        QColor("#ff7043"),  // 9: 预留
    };
    if (terrainId < 0 || terrainId >= 10) return QColor("#cccccc");
    return colors[terrainId];
}

QString TerrainColors::getName(int terrainId) {
    static const QString names[] = {
        "草地", "泥沼", "水面", "岩石", "沙地",
        "地形6", "地形7", "地形8", "地形9", "地形10"
    };
    if (terrainId < 0 || terrainId >= 10) return "未知";
    return names[terrainId];
}

// ==================== MazeCellItem ====================

MazeCellItem::MazeCellItem(int row, int col, qreal size, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, size, size, parent)
    , m_row(row)
    , m_col(col)
    , m_cellSize(size)
{
    setPos(col * size, row * size);
    setPen(QPen(QColor("#3a3a3a"), 0.5));
    setBrush(QBrush(QColor("#ffffff")));
    setAcceptHoverEvents(false);
}

void MazeCellItem::setAsWall() {
    // 3D 凸起墙壁效果
    QLinearGradient gradient(0, 0, m_cellSize, m_cellSize);
    gradient.setColorAt(0.0, QColor("#4a4a4a"));
    gradient.setColorAt(0.5, QColor("#3c3c3c"));
    gradient.setColorAt(1.0, QColor("#2e2e2e"));
    setBrush(QBrush(gradient));
    setPen(QPen(QColor("#555555"), 1.0));
}

void MazeCellItem::setAsPath() {
    setBrush(QBrush(QColor("#f5f5f5")));
    setPen(QPen(QColor("#d0d0d0"), 0.5));
}

void MazeCellItem::setAsTerrain(int terrainId) {
    QColor base = TerrainColors::getColor(terrainId);
    QLinearGradient gradient(0, 0, m_cellSize, m_cellSize);
    gradient.setColorAt(0.0, base.lighter(120));
    gradient.setColorAt(0.5, base);
    gradient.setColorAt(1.0, base.darker(110));
    setBrush(QBrush(gradient));
    setPen(QPen(base.darker(130), 0.5));
}

void MazeCellItem::setAsTerrainByCost(qreal ratio) {
    // 体力消耗梯度：低消耗(绿) → 中消耗(黄) → 高消耗(红)
    ratio = std::max(0.0, std::min(1.0, (double)ratio));
    int r, g, b;
    if (ratio < 0.5) {
        // 绿 → 黄
        qreal t = ratio / 0.5;
        r = (int)(76 + (255 - 76) * t);    // 76→255
        g = (int)(175 + (235 - 175) * t);  // 175→235
        b = (int)(80 * (1 - t));            // 80→0
    } else {
        // 黄 → 红
        qreal t = (ratio - 0.5) / 0.5;
        r = 255;
        g = (int)(235 * (1 - t));           // 235→0
        b = 0;
    }
    QColor base(r, g, b);
    QLinearGradient gradient(0, 0, m_cellSize, m_cellSize);
    gradient.setColorAt(0.0, base.lighter(120));
    gradient.setColorAt(0.5, base);
    gradient.setColorAt(1.0, base.darker(115));
    setBrush(QBrush(gradient));
    setPen(QPen(base.darker(140), 0.5));
}

void MazeCellItem::highlightAsEntry() {
    setBrush(QBrush(QColor("#4caf50")));
    setPen(QPen(QColor("#2e7d32"), 2.0));
}

void MazeCellItem::highlightAsExit() {
    setBrush(QBrush(QColor("#f44336")));
    setPen(QPen(QColor("#b71c1c"), 2.0));
}

void MazeCellItem::highlightAsWaypoint() {
    setBrush(QBrush(QColor("#ff9800")));
    setPen(QPen(QColor("#e65100"), 2.0));
}

// ==================== MazeScene ====================

MazeScene::MazeScene(QObject *parent)
    : QGraphicsScene(parent)
    , m_cellSize(40)
    , m_rows(0)
    , m_cols(0)
{
    setBackgroundBrush(QBrush(QColor("#2b2b2b")));
}

MazeScene::~MazeScene() {
    clearAll();
}

void MazeScene::clearAll() {
    clearPaths();
    // 删除单元格
    for (auto *cell : m_cells) {
        if (cell) {
            removeItem(cell);
            delete cell;
        }
    }
    m_cells.clear();
    // 删除标记
    for (auto *item : m_markerItems) {
        removeItem(item);
        delete item;
    }
    m_markerItems.clear();

    m_rows = 0;
    m_cols = 0;
}

void MazeScene::clearPaths() {
    for (auto *item : m_pathItems) {
        removeItem(item);
        delete item;
    }
    m_pathItems.clear();
}

void MazeScene::buildFromMaze(const MazeData *maze) {
    clearAll();

    if (!maze || maze->rows <= 0 || maze->cols <= 0) return;

    m_rows = maze->rows;
    m_cols = maze->cols;

    // 计算单元格大小，使迷宫适配场景
    const qreal maxSceneWidth = 900;
    const qreal maxSceneHeight = 750;
    qreal cellW = maxSceneWidth / m_cols;
    qreal cellH = maxSceneHeight / m_rows;
    m_cellSize = std::min(cellW, cellH);
    m_cellSize = std::max(m_cellSize, 12.0);   // 最小区块
    m_cellSize = std::min(m_cellSize, 60.0);    // 最大区块

    // 创建所有单元格
    m_cells.reserve(m_rows * m_cols);

    for (int i = 0; i < m_rows; i++) {
        for (int j = 0; j < m_cols; j++) {
            auto *cell = new MazeCellItem(i, j, m_cellSize);
            m_cells.push_back(cell);
            addItem(cell);

            if (maze->isWeighted) {
                // 带权迷宫：按地形类型着色
                // 每种地形有独立的特征颜色（草地绿、水面蓝、泥沼棕、岩石灰、沙地黄）
                int terrain = maze->grid[i][j];
                cell->setAsTerrain(terrain);
            } else {
                // 标准迷宫：0 通路（白色），1 墙壁（深色3D效果）
                if (maze->grid[i][j] == 1)
                    cell->setAsWall();
                else
                    cell->setAsPath();
            }
        }
    }

    // 绘制出入口和打卡点标记
    drawMarkers(maze);

    // 设置场景矩形（四周留边距，防止标签被裁剪）
    qreal margin = std::max(m_cellSize * 1.3, 35.0);
    setSceneRect(-margin, -margin,
                 m_cols * m_cellSize + 2 * margin,
                 m_rows * m_cellSize + 2 * margin);
}

void MazeScene::drawMarkers(const MazeData *maze) {
    // 清除旧标记
    for (auto *item : m_markerItems) {
        removeItem(item);
        delete item;
    }
    m_markerItems.clear();

    QFont markerFont("Microsoft YaHei", 9, QFont::Bold);

    // 入口标记 - 绿色圆形
    for (int i = 0; i < maze->entryCount; i++) {
        int r = maze->entries[i].row;
        int c = maze->entries[i].col;
        qreal x = c * m_cellSize + m_cellSize / 2;
        qreal y = r * m_cellSize + m_cellSize / 2;
        qreal radius = m_cellSize * 0.35;

        auto *circle = new QGraphicsEllipseItem(x - radius, y - radius, radius * 2, radius * 2);
        circle->setBrush(QBrush(QColor("#4caf50")));
        circle->setPen(QPen(QColor("#ffffff"), 2));
        addItem(circle);
        m_markerItems.push_back(circle);

        auto *text = new QGraphicsTextItem((maze->entryCount > 1)
            ? QString("入口%1").arg(i + 1) : QString("入口"));
        text->setDefaultTextColor(QColor("#ffffff"));
        text->setFont(markerFont);
        text->setPos(x - text->boundingRect().width() / 2, y - radius - 30);
        addItem(text);
        m_markerItems.push_back(text);
    }

    // 出口标记 - 红色圆形
    for (int i = 0; i < maze->exitCount; i++) {
        int r = maze->exits[i].row;
        int c = maze->exits[i].col;
        qreal x = c * m_cellSize + m_cellSize / 2;
        qreal y = r * m_cellSize + m_cellSize / 2;
        qreal radius = m_cellSize * 0.35;

        auto *circle = new QGraphicsEllipseItem(x - radius, y - radius, radius * 2, radius * 2);
        circle->setBrush(QBrush(QColor("#f44336")));
        circle->setPen(QPen(QColor("#ffffff"), 2));
        addItem(circle);
        m_markerItems.push_back(circle);

        auto *text = new QGraphicsTextItem((maze->exitCount > 1)
            ? QString("出口%1").arg(i + 1) : QString("出口"));
        text->setDefaultTextColor(QColor("#ffffff"));
        text->setFont(markerFont);
        text->setPos(x - text->boundingRect().width() / 2, y + radius + 4);
        addItem(text);
        m_markerItems.push_back(text);
    }

    // 打卡点标记 - 金色菱形
    for (int i = 0; i < maze->waypointCount; i++) {
        int r = maze->waypoints[i].row;
        int c = maze->waypoints[i].col;
        qreal cx = c * m_cellSize + m_cellSize / 2;
        qreal cy = r * m_cellSize + m_cellSize / 2;
        qreal s = m_cellSize * 0.3;

        // 菱形
        QPolygonF diamond;
        diamond << QPointF(cx, cy - s) << QPointF(cx + s, cy)
                << QPointF(cx, cy + s) << QPointF(cx - s, cy);
        auto *poly = new QGraphicsPolygonItem(diamond);
        poly->setBrush(QBrush(QColor("#ff9800")));
        poly->setPen(QPen(QColor("#ffffff"), 2));
        addItem(poly);
        m_markerItems.push_back(poly);

        auto *text = new QGraphicsTextItem(QString("打卡%1").arg(i + 1));
        text->setDefaultTextColor(QColor("#ffcc80"));
        text->setFont(markerFont);
        text->setPos(cx - text->boundingRect().width() / 2, cy - s - 30);
        addItem(text);
        m_markerItems.push_back(text);
    }
}

QColor MazeScene::pathColor(int index) const {
    static const QColor colors[] = {
        QColor("#00bcd4"),  // 青
        QColor("#ffeb3b"),  // 黄
        QColor("#e040fb"),  // 紫
        QColor("#76ff03"),  // 亮绿
        QColor("#ff6e40"),  // 橙
        QColor("#40c4ff"),  // 蓝
        QColor("#ff4081"),  // 粉
        QColor("#69f0ae"),  // 薄荷绿
    };
    return colors[index % 8];
}

void MazeScene::drawPath(const PathInfo *path, const QColor &color, qreal width) {
    if (!path || path->stepCount < 1) return;

    QPainterPath painterPath;
    qreal halfCell = m_cellSize / 2.0;

    // 起点
    qreal startX = path->points[0][1] * m_cellSize + halfCell;
    qreal startY = path->points[0][0] * m_cellSize + halfCell;
    painterPath.moveTo(startX, startY);

    for (int i = 1; i < path->stepCount; i++) {
        qreal x = path->points[i][1] * m_cellSize + halfCell;
        qreal y = path->points[i][0] * m_cellSize + halfCell;
        painterPath.lineTo(x, y);
    }

    // 发光底层
    auto *glowItem = new QGraphicsPathItem(painterPath);
    QPen glowPen(color.darker(150), width + 4);
    glowPen.setCapStyle(Qt::RoundCap);
    glowPen.setJoinStyle(Qt::RoundJoin);
    glowItem->setPen(glowPen);
    glowItem->setOpacity(0.3);
    addItem(glowItem);
    m_pathItems.push_back(glowItem);

    // 主线
    auto *pathItem = new QGraphicsPathItem(painterPath);
    QPen mainPen(color, width);
    mainPen.setCapStyle(Qt::RoundCap);
    mainPen.setJoinStyle(Qt::RoundJoin);
    pathItem->setPen(mainPen);
    pathItem->setZValue(10);
    addItem(pathItem);
    m_pathItems.push_back(pathItem);

    // 起点大圆点
    qreal dotR = m_cellSize * 0.2;
    auto *startDot = new QGraphicsEllipseItem(startX - dotR, startY - dotR, dotR * 2, dotR * 2);
    startDot->setBrush(QBrush(color.lighter(130)));
    startDot->setPen(QPen(Qt::white, 1.5));
    startDot->setZValue(11);
    addItem(startDot);
    m_pathItems.push_back(startDot);

    // 终点大圆点
    qreal endX = path->points[path->stepCount - 1][1] * m_cellSize + halfCell;
    qreal endY = path->points[path->stepCount - 1][0] * m_cellSize + halfCell;
    auto *endDot = new QGraphicsEllipseItem(endX - dotR, endY - dotR, dotR * 2, dotR * 2);
    endDot->setBrush(QBrush(color.lighter(130)));
    endDot->setPen(QPen(Qt::white, 1.5));
    endDot->setZValue(11);
    addItem(endDot);
    m_pathItems.push_back(endDot);
}

void MazeScene::drawAllPaths(const PathInfo *allPaths, int pathCount) {
    if (pathCount <= 0) return;

    // 限制显示条数，避免性能问题
    int displayCount = std::min(pathCount, 100);
    for (int i = 0; i < displayCount; i++) {
        drawPath(&allPaths[i], pathColor(i), 2.0);
    }
}
