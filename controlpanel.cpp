#include "controlpanel.h"
#include <QFileDialog>
#include <QFileInfo>

ControlPanel::ControlPanel(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyle();
    setMinimumWidth(300);
    setMaximumWidth(340);
}

void ControlPanel::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);

    // 标题
    auto *titleLabel = new QLabel("迷宫求解系统");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setObjectName("titleLabel");
    mainLayout->addWidget(titleLabel);

    // ===== 文件操作组 =====
    auto *fileGroup = new QGroupBox(" 文件操作 ");
    auto *fileLayout = new QVBoxLayout(fileGroup);
    fileLayout->setSpacing(8);

    // 加载
    auto *loadRow = new QHBoxLayout();
    m_fileNameEdit = new QLineEdit();
    m_fileNameEdit->setPlaceholderText("迷宫文件名...");
    m_fileNameEdit->setText("maze1.txt");
    m_loadBtn = new QPushButton("加载");
    m_loadBtn->setObjectName("primaryBtn");
    loadRow->addWidget(m_fileNameEdit, 1);
    loadRow->addWidget(m_loadBtn);
    fileLayout->addLayout(loadRow);

    // 生成
    auto *genRow = new QHBoxLayout();
    m_rowsSpin = new QSpinBox();
    m_rowsSpin->setRange(5, 50);
    m_rowsSpin->setValue(10);
    m_rowsSpin->setPrefix("行: ");
    m_colsSpin = new QSpinBox();
    m_colsSpin->setRange(5, 50);
    m_colsSpin->setValue(10);
    m_colsSpin->setPrefix("列: ");
    m_generateBtn = new QPushButton("生成");
    m_generateBtn->setObjectName("accentBtn");
    genRow->addWidget(m_rowsSpin);
    genRow->addWidget(m_colsSpin);
    genRow->addWidget(m_generateBtn);
    fileLayout->addLayout(genRow);

    mainLayout->addWidget(fileGroup);

    // ===== 求解算法组 =====
    auto *solveGroup = new QGroupBox(" 路径求解 ");
    auto *solveLayout = new QVBoxLayout(solveGroup);
    solveLayout->setSpacing(6);

    m_findAllBtn = new QPushButton("求解所有通路 (DFS)");
    m_findAllBtn->setObjectName("solveBtn");
    solveLayout->addWidget(m_findAllBtn);

    m_shortestBtn = new QPushButton("最短步数路径 (BFS)");
    m_shortestBtn->setObjectName("solveBtn");
    solveLayout->addWidget(m_shortestBtn);

    m_minTurnBtn = new QPushButton("最少转弯路径");
    m_minTurnBtn->setObjectName("solveBtn");
    solveLayout->addWidget(m_minTurnBtn);

    m_minCostBtn = new QPushButton("最小体力路径 (Dijkstra)");
    m_minCostBtn->setObjectName("solveBtn");
    solveLayout->addWidget(m_minCostBtn);

    m_multiEntryBtn = new QPushButton("多出入口最优路径");
    m_multiEntryBtn->setObjectName("solveBtn");
    solveLayout->addWidget(m_multiEntryBtn);

    m_waypointBtn = new QPushButton("打卡点最优路径");
    m_waypointBtn->setObjectName("solveBtn");
    solveLayout->addWidget(m_waypointBtn);

    mainLayout->addWidget(solveGroup);

    // ===== 保存组 =====
    auto *saveGroup = new QGroupBox(" 保存 ");
    auto *saveLayout = new QHBoxLayout(saveGroup);
    m_saveFileNameEdit = new QLineEdit();
    m_saveFileNameEdit->setPlaceholderText("保存为...");
    m_saveFileNameEdit->setText("my_maze.txt");
    m_saveBtn = new QPushButton("保存");
    m_saveBtn->setObjectName("secondaryBtn");
    saveLayout->addWidget(m_saveFileNameEdit, 1);
    saveLayout->addWidget(m_saveBtn);
    mainLayout->addWidget(saveGroup);

    // ===== 结果信息区 =====
    auto *resultGroup = new QGroupBox(" 结果信息 ");
    auto *resultLayout = new QVBoxLayout(resultGroup);
    m_resultView = new QTextEdit();
    m_resultView->setReadOnly(true);
    m_resultView->setMaximumHeight(180);
    m_resultView->setPlaceholderText("求解结果将显示在这里...");
    m_resultView->setObjectName("resultView");
    resultLayout->addWidget(m_resultView);

    // 清除按钮
    m_clearBtn = new QPushButton("清除结果");
    m_clearBtn->setObjectName("secondaryBtn");
    resultLayout->addWidget(m_clearBtn);

    mainLayout->addWidget(resultGroup);

    // 弹性空间
    mainLayout->addStretch();

    // ===== 信号连接 =====
    connect(m_loadBtn, &QPushButton::clicked, this, [this]() {
        QString fn = m_fileNameEdit->text().trimmed();
        if (!fn.isEmpty()) emit loadFromFile(fn);
    });

    connect(m_generateBtn, &QPushButton::clicked, this, [this]() {
        emit generateMaze(m_rowsSpin->value(), m_colsSpin->value());
    });

    connect(m_findAllBtn, &QPushButton::clicked, this, &ControlPanel::findAllPaths);
    connect(m_shortestBtn, &QPushButton::clicked, this, &ControlPanel::showShortestPath);
    connect(m_minTurnBtn, &QPushButton::clicked, this, &ControlPanel::showMinTurnPath);
    connect(m_minCostBtn, &QPushButton::clicked, this, &ControlPanel::showMinCostPath);
    connect(m_multiEntryBtn, &QPushButton::clicked, this, &ControlPanel::showMultiEntryExitPath);
    connect(m_waypointBtn, &QPushButton::clicked, this, &ControlPanel::showWaypointPath);

    connect(m_saveBtn, &QPushButton::clicked, this, [this]() {
        QString fn = m_saveFileNameEdit->text().trimmed();
        if (!fn.isEmpty()) emit saveToFile(fn);
    });

    connect(m_clearBtn, &QPushButton::clicked, this, [this]() {
        m_resultView->clear();
        emit clearAll();
    });
}

void ControlPanel::applyStyle() {
    // 整体面板样式
    setStyleSheet(R"(
        QWidget {
            background-color: #252526;
            color: #cccccc;
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
            font-size: 13px;
        }

        #titleLabel {
            font-size: 20px;
            font-weight: bold;
            color: #ffffff;
            padding: 8px 0;
            letter-spacing: 2px;
        }

        QGroupBox {
            border: 1px solid #3e3e42;
            border-radius: 6px;
            margin-top: 8px;
            padding-top: 16px;
            font-weight: bold;
            color: #aaaaaa;
            font-size: 12px;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
            color: #8bc34a;
        }

        QLineEdit, QSpinBox {
            background-color: #3c3c3c;
            border: 1px solid #555555;
            border-radius: 4px;
            padding: 6px 10px;
            color: #e0e0e0;
            font-size: 13px;
        }

        QLineEdit:focus, QSpinBox:focus {
            border-color: #8bc34a;
        }

        QSpinBox::up-button, QSpinBox::down-button {
            background-color: #4a4a4a;
            border-radius: 2px;
            width: 18px;
        }

        QPushButton {
            border: none;
            border-radius: 4px;
            padding: 7px 14px;
            font-weight: bold;
            font-size: 13px;
        }

        QPushButton:hover {
            opacity: 0.9;
        }

        QPushButton:pressed {
            opacity: 0.7;
        }

        #primaryBtn {
            background-color: #0e639c;
            color: white;
        }

        #primaryBtn:hover {
            background-color: #1177bb;
        }

        #accentBtn {
            background-color: #388e3c;
            color: white;
        }

        #accentBtn:hover {
            background-color: #43a047;
        }

        #solveBtn {
            background-color: #3c3c3c;
            color: #e0e0e0;
            text-align: left;
            padding: 9px 14px;
            border-left: 3px solid #0e639c;
            border-radius: 2px;
        }

        #solveBtn:hover {
            background-color: #4a4a4a;
            border-left-color: #2196f3;
        }

        #secondaryBtn {
            background-color: #3c3c3c;
            color: #bbbbbb;
        }

        #secondaryBtn:hover {
            background-color: #4a4a4a;
            color: #ffffff;
        }

        #resultView {
            background-color: #1e1e1e;
            border: 1px solid #3e3e3e;
            border-radius: 4px;
            color: #d4d4d4;
            font-family: "Consolas", "Courier New", monospace;
            font-size: 12px;
            padding: 6px;
        }
    )");
}

QString ControlPanel::fileName() const {
    return m_fileNameEdit->text().trimmed();
}

int ControlPanel::mazeRows() const {
    return m_rowsSpin->value();
}

int ControlPanel::mazeCols() const {
    return m_colsSpin->value();
}

QString ControlPanel::saveFileName() const {
    return m_saveFileNameEdit->text().trimmed();
}

void ControlPanel::showResult(const QString &text) {
    m_resultView->setText(text);
}

void ControlPanel::appendResult(const QString &text) {
    m_resultView->append(text);
}

void ControlPanel::clearResult() {
    m_resultView->clear();
}
