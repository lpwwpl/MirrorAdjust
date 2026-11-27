#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QVector>

class QDoubleSpinBox;
class QPushButton;
class QLabel;
class QTableWidget;
class QGroupBox;
class QComboBox;
class QSpinBox;
class QPoint;

struct IterationRecord
{
    int round = 0;
    double zA = 0.0, zB = 0.0, zC = 0.0, zD = 0.0;
    double signedDelta = 0.0;
    double cumulativeDelta = 0.0;
    bool clockwise = true;
    bool manual = false;
    bool hasDelta = true;        // false 表示该轮仅测量并已收敛，没有新增 δi
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onMeasureClicked();
    void onManualDeltaClicked();
    void onResetIterationClicked();
    void onImportClicked();
    void onExportClicked();
    void onCalculateOffsetClicked();
    void updateCDirectionDisplay();
    void onHistoryCellDoubleClicked(int row, int column);
    void onPrecisionChanged(int value);
    void onFinalDeltaChanged(double value);
    void onThetaChanged(double value);
    void onParameterChanged(double value);
    void onHChanged(double value);
    void onRadiusChanged(double value);
    void onHistoryContextMenuRequested(const QPoint &pos);

private:
    void createUi();
    QLabel *createValueLabel(const QString &text = QString::fromUtf8("--"));
    void resetIterationState();
    void showFinalResult(bool showError = true);
    void showStep1Result();
    void appendHistoryRow(const IterationRecord &record);
    void rebuildHistoryTable();
    void truncateHistoryAfter(int keepRow);
    QString directionText(bool clockwise) const;
    void applyPrecisionToInputs();

private:
    // 平面圆镜四点 Z 值（每一轮重新输入）
    QDoubleSpinBox *spinZA = nullptr;
    QDoubleSpinBox *spinZB = nullptr;
    QDoubleSpinBox *spinZC = nullptr;
    QDoubleSpinBox *spinZD = nullptr;

    // ABCD 四点直径测量
    QDoubleSpinBox *spinDiameterA = nullptr;
    QDoubleSpinBox *spinDiameterB = nullptr;
    QDoubleSpinBox *spinDiameterC = nullptr;
    QDoubleSpinBox *spinDiameterD = nullptr;

    // 五轴机器人
    QDoubleSpinBox *spinC0 = nullptr;
    QDoubleSpinBox *spinA0 = nullptr;
    QLabel *labelCDirection = nullptr;

    // 参数
    QDoubleSpinBox *spinRadius = nullptr;
    QDoubleSpinBox *spinH = nullptr;
    QDoubleSpinBox *spinY1Input = nullptr;
    QDoubleSpinBox *spinTrim = nullptr;
    QDoubleSpinBox *spinCOffset = nullptr;
    QDoubleSpinBox *spinDOffset = nullptr;
    QDoubleSpinBox *spinTolerance = nullptr;

    // 迭代过程
    QLabel *labelIteration = nullptr;
    QLabel *labelCdError = nullptr;
    QLabel *labelStatus = nullptr;
    QTableWidget *tableDeltaHistory = nullptr;
    QPushButton *btnMeasure = nullptr;
    QPushButton *btnResetIteration = nullptr;
    QPushButton *btnCalculateOffset = nullptr;
    QDoubleSpinBox *spinManualDelta = nullptr;
    QComboBox *comboManualDirection = nullptr;
    QPushButton *btnManualDelta = nullptr;
    QGroupBox *diameterGroup = nullptr;
    QSpinBox *spinPrecision = nullptr;
    int displayPrecision = 6;

    int iterationCount = 0;
    double deltaTotal = 0.0;       // 各轮 |δi| 之和，仅用于兼容导出/统计
    double signedDeltaTotal = 0.0; // C轴实际带方向累计修正
    bool converged = false;
    QVector<IterationRecord> iterationHistory;
    int historyEditRow = -1; // 双击第 i 行后，下次“计算本轮”直接更新该第 i 行，保留后续轮次

    // 第1轮输入快照：“重新开始”时恢复到这一组用户输入值
    bool firstRoundSnapshotValid = false;
    double firstZA = 0.0;
    double firstZB = 0.0;
    double firstZC = 0.0;
    double firstZD = 0.0;
    double firstDiameterA = 0.0;
    double firstDiameterB = 0.0;
    double firstDiameterC = 0.0;
    double firstDiameterD = 0.0;
    double firstC0 = 0.0;
    double firstA0 = 0.0;
    double firstR = 85.0;
    double firstH = 95.0;
    double firstY1Input = 0.0;
    double firstE = 0.151;
    double firstCOffset = 0.0;
    double firstDOffset = 0.0;
    double firstTolerance = 0.002;

    // 输出
    QDoubleSpinBox *spinFinalDelta = nullptr;
    QDoubleSpinBox *spinTheta = nullptr;
    QDoubleSpinBox *spinC1Result = nullptr;
    QDoubleSpinBox *spinA1Result = nullptr;
    QLabel *labelY1 = nullptr;
    QLabel *labelY2 = nullptr;
    QLabel *labelY3 = nullptr;
    QLabel *labelX1 = nullptr;
    QLabel *labelX2 = nullptr;
    QLabel *labelX3 = nullptr;
    QLabel *labelY4 = nullptr;
    QLabel *labelYTotal = nullptr;
    QLabel *labelXTotal = nullptr;

};

#endif // MAINWINDOW_H
