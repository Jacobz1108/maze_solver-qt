#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStatusBar>
#include <QLabel>
#include <QMessageBox>
#include "core/maze.h"
#include "mazescene.h"
#include "mazewidget.h"
#include "controlpanel.h"
#include "pathanimator.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLoadFromFile(const QString &filename);
    void onGenerateMaze(int rows, int cols);
    void onFindAllPaths();
    void onShowShortestPath();
    void onShowMinTurnPath();
    void onShowMinCostPath();
    void onShowMultiEntryExitPath();
    void onShowWaypointPath();
    void onSaveToFile(const QString &filename);
    void onClearAll();

private:
    void setupUI();
    void updateStatusBar();
    void showError(const QString &msg);
    void showInfo(const QString &msg);
    bool ensureMazeLoaded();
    bool ensureSolved();

    // 迷宫数据
    MazeData m_mazeData;
    PathInfo *m_allPaths;
    int m_pathCount;
    bool m_hasMaze;
    bool m_solved;

    // 默认迷宫文件路径
    QString m_defaultMazeDir;

    // UI 组件
    MazeScene *m_scene;
    MazeWidget *m_view;
    ControlPanel *m_panel;
    PathAnimator *m_animator;

    QLabel *m_statusMazeInfo;
};

#endif // MAINWINDOW_H
