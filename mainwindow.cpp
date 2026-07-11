#include "mainwindow.h"
#include <QHBoxLayout>
#include <QSplitter>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QApplication>
#include <QDir>
#include <QScrollBar>
#include <cstdlib>
#include <cstring>
#include <cstring>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_allPaths(nullptr)
    , m_pathCount(0)
    , m_hasMaze(false)
    , m_solved(false)
{
    // 默认迷宫文件目录
    m_defaultMazeDir = QDir::homePath() + "/Desktop/数据结构课设/maze";

    // 初始化迷宫数据
    memset(&m_mazeData, 0, sizeof(m_mazeData));

    // 分配路径存储
    m_allPaths = (PathInfo*)malloc(sizeof(PathInfo) * MAX_PATHS);
    if (m_allPaths) {
        memset(m_allPaths, 0, sizeof(PathInfo) * MAX_PATHS);
    }

    setupUI();

    // 窗口属性
    setWindowTitle("迷宫求解系统");
    resize(1200, 800);
    setMinimumSize(900, 600);
}

MainWindow::~MainWindow() {
    if (m_allPaths) {
        free(m_allPaths);
        m_allPaths = nullptr;
    }
}

void MainWindow::setupUI() {
    // 中央组件
    auto *centralWidget = new QWidget();
    setCentralWidget(centralWidget);

    auto *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 左侧：迷宫视图
    m_scene = new MazeScene(this);
    m_view = new MazeWidget();
    m_view->setMazeScene(m_scene);
    mainLayout->addWidget(m_view, 1);

    // 右侧：控制面板
    m_panel = new ControlPanel();
    mainLayout->addWidget(m_panel, 0);

    // 路径动画器
    m_animator = new PathAnimator(m_scene, this);

    // 状态栏
    m_statusMazeInfo = new QLabel("就绪 - 请加载或生成迷宫");
    m_statusMazeInfo->setStyleSheet("color: #aaaaaa; padding: 2px 10px;");
    statusBar()->addWidget(m_statusMazeInfo, 1);
    statusBar()->setStyleSheet(
        "QStatusBar { background-color: #007acc; border-top: 1px solid #007acc; }"
        "QStatusBar::item { border: none; }");

    // ===== 菜单栏 =====
    auto *fileMenu = menuBar()->addMenu("文件(&F)");

    auto *loadAction = fileMenu->addAction("加载迷宫...");
    loadAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(loadAction, &QAction::triggered, this, [this]() {
        QString fn = QFileDialog::getOpenFileName(this, "打开迷宫文件",
            m_defaultMazeDir, "迷宫文件 (*.txt);;所有文件 (*.*)");
        if (!fn.isEmpty()) onLoadFromFile(fn);
    });

    auto *saveAction = fileMenu->addAction("保存迷宫...");
    saveAction->setShortcut(QKeySequence("Ctrl+S"));
    connect(saveAction, &QAction::triggered, this, [this]() {
        QString fn = QFileDialog::getSaveFileName(this, "保存迷宫文件",
            m_defaultMazeDir + "/my_maze.txt", "迷宫文件 (*.txt)");
        if (!fn.isEmpty()) onSaveToFile(fn);
    });

    fileMenu->addSeparator();

    auto *exitAction = fileMenu->addAction("退出(&X)");
    exitAction->setShortcut(QKeySequence("Alt+F4"));
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    auto *viewMenu = menuBar()->addMenu("视图(&V)");
    auto *fitAction = viewMenu->addAction("适应窗口");
    fitAction->setShortcut(QKeySequence("Ctrl+0"));
    connect(fitAction, &QAction::triggered, this, [this]() { m_view->fitInView(); });

    auto *clearPathAction = viewMenu->addAction("清除路径显示");
    clearPathAction->setShortcut(QKeySequence("Ctrl+D"));
    connect(clearPathAction, &QAction::triggered, this, [this]() {
        m_scene->clearPaths();
        statusBar()->showMessage("已清除路径显示", 3000);
    });

    menuBar()->setStyleSheet(
        "QMenuBar { background-color: #2d2d30; color: #cccccc; padding: 2px; }"
        "QMenuBar::item:selected { background-color: #3e3e42; }"
        "QMenu { background-color: #2d2d30; color: #cccccc; border: 1px solid #3e3e42; }"
        "QMenu::item:selected { background-color: #094771; }"
    );

    // ===== 信号连接 =====
    connect(m_panel, &ControlPanel::loadFromFile, this, &MainWindow::onLoadFromFile);
    connect(m_panel, &ControlPanel::generateMaze, this, &MainWindow::onGenerateMaze);
    connect(m_panel, &ControlPanel::findAllPaths, this, &MainWindow::onFindAllPaths);
    connect(m_panel, &ControlPanel::showShortestPath, this, &MainWindow::onShowShortestPath);
    connect(m_panel, &ControlPanel::showMinTurnPath, this, &MainWindow::onShowMinTurnPath);
    connect(m_panel, &ControlPanel::showMinCostPath, this, &MainWindow::onShowMinCostPath);
    connect(m_panel, &ControlPanel::showMultiEntryExitPath, this, &MainWindow::onShowMultiEntryExitPath);
    connect(m_panel, &ControlPanel::showWaypointPath, this, &MainWindow::onShowWaypointPath);
    connect(m_panel, &ControlPanel::saveToFile, this, &MainWindow::onSaveToFile);
    connect(m_panel, &ControlPanel::clearAll, this, &MainWindow::onClearAll);
}

// ==================== 文件操作 ====================

void MainWindow::onLoadFromFile(const QString &filename) {
    // 尝试在当前目录和默认迷宫目录查找
    QString fullPath = filename;
    QFileInfo fi(filename);
    if (!fi.exists()) {
        fullPath = m_defaultMazeDir + "/" + filename;
        fi.setFile(fullPath);
    }
    if (!fi.exists()) {
        // 让用户选择
        fullPath = QFileDialog::getOpenFileName(this, "选择迷宫文件",
            m_defaultMazeDir, "迷宫文件 (*.txt);;所有文件 (*.*)");
        if (fullPath.isEmpty()) return;
    }

    // 将QString转为本地编码的const char*
    QByteArray pathBytes = fullPath.toLocal8Bit();
    const char* cPath = pathBytes.constData();

    int result = loadFromFile(cPath, &m_mazeData);
    if (!result) {
        showError(QString("加载迷宫失败！\n%1").arg(QString::fromLocal8Bit(g_lastError)));
        return;
    }

    m_hasMaze = true;
    m_solved = false;
    m_scene->clearPaths();
    m_scene->buildFromMaze(&m_mazeData);
    m_view->fitInView();

    QString info = QString("加载成功！%1 %2×%3  入口:%4  出口:%5")
        .arg(m_mazeData.isWeighted ? "带权迷宫" : "标准迷宫")
        .arg(m_mazeData.rows).arg(m_mazeData.cols)
        .arg(m_mazeData.entryCount).arg(m_mazeData.exitCount);
    if (m_mazeData.waypointCount > 0)
        info += QString("  打卡点:%1").arg(m_mazeData.waypointCount);

    m_panel->showResult(info);
    updateStatusBar();
    statusBar()->showMessage("迷宫已加载: " + fullPath, 5000);
}

void MainWindow::onGenerateMaze(int rows, int cols) {
    generateMaze(rows, cols, &m_mazeData);

    m_hasMaze = true;
    m_solved = false;
    m_scene->clearPaths();
    m_scene->buildFromMaze(&m_mazeData);
    m_view->fitInView();

    QString info = QString("自动生成迷宫 %1×%2").arg(m_mazeData.rows).arg(m_mazeData.cols);
    m_panel->showResult(info);
    updateStatusBar();
    statusBar()->showMessage("迷宫已生成", 3000);
}

void MainWindow::onSaveToFile(const QString &filename) {
    if (!m_hasMaze) {
        showError("没有迷宫可保存，请先加载或生成迷宫。");
        return;
    }
    QString fullPath = filename;
    if (QFileInfo(filename).isRelative()) {
        fullPath = m_defaultMazeDir + "/" + filename;
    }
    QByteArray pathBytes = fullPath.toLocal8Bit();
    if (saveToFile(pathBytes.constData(), &m_mazeData)) {
        statusBar()->showMessage("迷宫已保存到: " + fullPath, 5000);
        m_panel->appendResult(QString("已保存到 %1").arg(fullPath));
    } else {
        showError("保存失败！");
    }
}

// ==================== 求解操作 ====================

void MainWindow::onFindAllPaths() {
    if (!ensureMazeLoaded()) return;

    m_pathCount = 0;
    int cnt = findAllPaths(&m_mazeData, m_allPaths, &m_pathCount);

    if (cnt == 0) {
        m_solved = false;
        m_panel->showResult("迷宫无解，无法从入口到达出口。");
        statusBar()->showMessage("无解", 3000);
        return;
    }

    m_solved = true;
    m_scene->clearPaths();

    QString info = QString("DFS 找到 %1 条通路").arg(m_pathCount);
    m_panel->showResult(info);

    if (m_pathCount <= 100) {
        m_scene->drawAllPaths(m_allPaths, m_pathCount);
        m_panel->appendResult(QString("已显示全部 %1 条路径 (不同颜色)").arg(m_pathCount));
    } else {
        m_panel->appendResult(QString("路径过多 (%1条)，仅显示前100条").arg(m_pathCount));
        // 显示前 100 条
        m_scene->drawAllPaths(m_allPaths, 100);
    }

    updateStatusBar();
}

void MainWindow::onShowShortestPath() {
    if (!ensureMazeLoaded() || !ensureSolved()) return;

    PathInfo best;
    getShortestPathBySteps(m_allPaths, m_pathCount, &best);

    m_scene->clearPaths();
    m_scene->drawPath(&best, QColor("#00e5ff"), 3.5);

    QString info = QString("最短步数路径:\n步数: %1  转弯: %2")
        .arg(best.stepCount).arg(best.turns);
    if (m_mazeData.isWeighted && best.totalCost > 0)
        info += QString("  体力消耗: %1").arg(best.totalCost);
    m_panel->showResult(info);
    statusBar()->showMessage(QString("最短路径: %1 步").arg(best.stepCount), 3000);
}

void MainWindow::onShowMinTurnPath() {
    if (!ensureMazeLoaded() || !ensureSolved()) return;

    PathInfo best;
    getMinTurnPath(m_allPaths, m_pathCount, &best);

    m_scene->clearPaths();
    m_scene->drawPath(&best, QColor("#76ff03"), 3.5);

    QString info = QString("最少转弯路径:\n步数: %1  转弯: %2")
        .arg(best.stepCount).arg(best.turns);
    m_panel->showResult(info);
    statusBar()->showMessage(QString("最少转弯: %1 次").arg(best.turns), 3000);
}

void MainWindow::onShowMinCostPath() {
    if (!ensureMazeLoaded()) return;

    if (!m_mazeData.isWeighted) {
        showError("当前迷宫不是带权迷宫，无法计算体力消耗。\n请加载带权迷宫文件（如 weight_maze.txt）。");
        return;
    }

    PathInfo result;
    if (dijkstraMinCost(&m_mazeData, &result)) {
        m_scene->clearPaths();
        m_scene->drawPath(&result, QColor("#ffab00"), 3.5);

        QString info = QString("最小体力路径 (Dijkstra):\n步数: %1  体力消耗: %2  转弯: %3")
            .arg(result.stepCount).arg(result.totalCost).arg(result.turns);
        m_panel->showResult(info);
        statusBar()->showMessage(QString("最小体力: %1").arg(result.totalCost), 3000);
    } else {
        showError("无法找到路径（可能入口或出口被阻塞）。");
    }
}

void MainWindow::onShowMultiEntryExitPath() {
    if (!ensureMazeLoaded()) return;

    if (m_mazeData.entryCount <= 1 && m_mazeData.exitCount <= 1) {
        showError("当前迷宫仅有单一出入口，请使用其他求解选项。\n提示：加载含多出入口的迷宫文件。");
        return;
    }

    PathInfo result;
    if (findMultiEntryExitPath(&m_mazeData, &result)) {
        m_scene->clearPaths();
        m_scene->drawPath(&result, QColor("#e040fb"), 3.5);

        QString info = QString("多出入口最优路径:\n步数: %1  转弯: %2")
            .arg(result.stepCount).arg(result.turns);
        m_panel->showResult(info);
        statusBar()->showMessage("多出入口最优路径已显示", 3000);
    } else {
        showError("无法找到任意入口到出口的路径。");
    }
}

void MainWindow::onShowWaypointPath() {
    if (!ensureMazeLoaded()) return;

    if (m_mazeData.waypointCount == 0) {
        showError("当前迷宫没有打卡点。\n请加载含 WAYPOINTS 的迷宫文件。");
        return;
    }

    PathInfo result;
    if (findWaypointPath(&m_mazeData, &result)) {
        m_scene->clearPaths();
        m_scene->drawPath(&result, QColor("#ff6e40"), 3.5);

        QString info = QString("打卡点最优路径:\n步数: %1  打卡点: %2")
            .arg(result.stepCount).arg(m_mazeData.waypointCount);
        m_panel->showResult(info);
        statusBar()->showMessage("打卡点最优路径已显示", 3000);
    } else {
        showError("无法找到经过所有打卡点的路径。");
    }
}

void MainWindow::onClearAll() {
    m_scene->clearPaths();
}

// ==================== 辅助函数 ====================

void MainWindow::updateStatusBar() {
    if (m_hasMaze) {
        QString info = QString("%1 %2×%3  入口:%4  出口:%5  %6")
            .arg(m_mazeData.isWeighted ? "带权" : "标准")
            .arg(m_mazeData.rows).arg(m_mazeData.cols)
            .arg(m_mazeData.entryCount).arg(m_mazeData.exitCount)
            .arg(m_solved ? QString("已求解(%1条)").arg(m_pathCount) : "未求解");
        m_statusMazeInfo->setText(info);
    } else {
        m_statusMazeInfo->setText("就绪 - 请加载或生成迷宫");
    }
}

bool MainWindow::ensureMazeLoaded() {
    if (!m_hasMaze) {
        showError("请先加载迷宫文件或生成迷宫。");
        return false;
    }
    return true;
}

bool MainWindow::ensureSolved() {
    if (!m_solved) {
        // 自动尝试求解
        onFindAllPaths();
        if (!m_solved) {
            showError("请先执行'求解所有通路'。");
            return false;
        }
    }
    return true;
}

void MainWindow::showError(const QString &msg) {
    QMessageBox box(QMessageBox::Warning, "提示", msg, QMessageBox::Ok, this);
    box.setStyleSheet(
        "QMessageBox { background-color: #2d2d30; color: #cccccc; }"
        "QMessageBox QLabel { color: #cccccc; font-size: 14px; }"
        "QPushButton { background-color: #0e639c; color: white; padding: 6px 20px; "
        "  border-radius: 4px; font-weight: bold; }"
    );
    box.exec();
}

void MainWindow::showInfo(const QString &msg) {
    statusBar()->showMessage(msg, 5000);
}
