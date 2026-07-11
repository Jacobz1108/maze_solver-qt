#ifndef CONTROLPANEL_H
#define CONTROLPANEL_H

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QSpinBox>
#include <QLabel>
#include <QTextEdit>
#include <QGroupBox>
#include <QVBoxLayout>

class ControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit ControlPanel(QWidget *parent = nullptr);

    // 获取用户输入
    QString fileName() const;
    int mazeRows() const;
    int mazeCols() const;
    QString saveFileName() const;

    // 显示结果信息
    void showResult(const QString &text);
    void appendResult(const QString &text);
    void clearResult();

signals:
    void loadFromFile(const QString &filename);
    void generateMaze(int rows, int cols);
    void findAllPaths();
    void showShortestPath();
    void showMinTurnPath();
    void showMinCostPath();
    void showMultiEntryExitPath();
    void showWaypointPath();
    void saveToFile(const QString &filename);
    void clearAll();

private:
    void setupUI();
    void applyStyle();

    QLineEdit *m_fileNameEdit;
    QSpinBox *m_rowsSpin;
    QSpinBox *m_colsSpin;
    QLineEdit *m_saveFileNameEdit;
    QTextEdit *m_resultView;

    QPushButton *m_loadBtn;
    QPushButton *m_generateBtn;
    QPushButton *m_findAllBtn;
    QPushButton *m_shortestBtn;
    QPushButton *m_minTurnBtn;
    QPushButton *m_minCostBtn;
    QPushButton *m_multiEntryBtn;
    QPushButton *m_waypointBtn;
    QPushButton *m_saveBtn;
    QPushButton *m_clearBtn;
};

#endif // CONTROLPANEL_H
