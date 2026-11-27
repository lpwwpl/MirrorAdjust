#include "mainwindow.h"
#include "calculator.h"

#include <QWidget>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QFont>
#include <QTableWidget>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QToolBar>
#include <QAction>
#include <QComboBox>
#include <QSpinBox>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cmath>
#include <QtGlobal>
#include <QSignalBlocker>
#include <QMenu>
#include <QPoint>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    createUi();
}

QLabel *MainWindow::createValueLabel(const QString &text)
{
    QLabel *label = new QLabel(text, this);
    QFont font;
    font.setBold(true);
    font.setPointSize(10);
    label->setFont(font);
    label->setMinimumWidth(82);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return label;
}

QString MainWindow::directionText(bool clockwise) const
{
    return clockwise ? QString::fromUtf8("顺时针") : QString::fromUtf8("逆时针");
}

void MainWindow::createUi()
{
    setWindowTitle(QString::fromUtf8("平面圆镜五轴偏差计算 - 迭代微调"));

    QToolBar *toolBar = addToolBar(QString::fromUtf8("工具"));
    toolBar->setMovable(false);
    QAction *actionImport = toolBar->addAction(QString::fromUtf8("导入"));
    QAction *actionExport = toolBar->addAction(QString::fromUtf8("导出"));
    toolBar->addSeparator();
    QAction *actionRestart = toolBar->addAction(QString::fromUtf8("重新开始"));
    toolBar->addSeparator();
    toolBar->addWidget(new QLabel(QString::fromUtf8("小数位："), this));
    spinPrecision = new QSpinBox(this);
    spinPrecision->setRange(0, 12);
    spinPrecision->setValue(6);
    spinPrecision->setFixedWidth(58);
    spinPrecision->setToolTip(QString::fromUtf8("设置界面输入、历史记录和计算结果保留的小数位数，默认 6 位。"));
    toolBar->addWidget(spinPrecision);
    connect(spinPrecision, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onPrecisionChanged);
    connect(actionImport, &QAction::triggered, this, &MainWindow::onImportClicked);
    connect(actionExport, &QAction::triggered, this, &MainWindow::onExportClicked);
    connect(actionRestart, &QAction::triggered, this, &MainWindow::onResetIterationClicked);

    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QHBoxLayout *rootLayout = new QHBoxLayout(centralWidget);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(14);

    QWidget *leftPanel = new QWidget(centralWidget);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(12);
    leftPanel->setMinimumWidth(365);
    leftPanel->setMaximumWidth(395);

    QWidget *centerPanel = new QWidget(centralWidget);
    QVBoxLayout *centerLayout = new QVBoxLayout(centerPanel);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(10);

    rootLayout->addWidget(leftPanel, 0);
    rootLayout->addWidget(centerPanel, 1);

    QLabel *title = new QLabel(QString::fromUtf8("平面圆镜 / 五轴机器人偏差计算"), this);
    QFont titleFont;
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);
    centerLayout->addWidget(title);

    // 1. Z 值
    QGroupBox *mirrorGroup = new QGroupBox(QString::fromUtf8("1. 平面圆镜四点 Z 值"), this);
    QGridLayout *mirrorLayout = new QGridLayout(mirrorGroup);
    mirrorLayout->setHorizontalSpacing(8);
    mirrorLayout->setVerticalSpacing(6);

    spinZA = new QDoubleSpinBox(this);
    spinZB = new QDoubleSpinBox(this);
    spinZC = new QDoubleSpinBox(this);
    spinZD = new QDoubleSpinBox(this);
    for (QDoubleSpinBox *box : {spinZA, spinZB, spinZC, spinZD})
    {
        box->setDecimals(6);
        box->setRange(-100000.0, 100000.0);
        box->setSingleStep(0.001);
        box->setSuffix(QString::fromUtf8(" mm"));
        box->setFixedWidth(96);
    }

    spinZA->setValue(9.870000);
    spinZB->setValue(9.790000);
    spinZC->setValue(9.842000);
    spinZD->setValue(9.822000);

    QLabel *labelZA = new QLabel(QString::fromUtf8("A 点"), this);
    QLabel *labelZB = new QLabel(QString::fromUtf8("B 点"), this);
    QLabel *labelZC = new QLabel(QString::fromUtf8("C 点"), this);
    QLabel *labelZD = new QLabel(QString::fromUtf8("D 点"), this);
    for (QLabel *label : {labelZA, labelZB, labelZC, labelZD}) label->setAlignment(Qt::AlignCenter);

    mirrorLayout->addWidget(labelZA, 0, 1);
    mirrorLayout->addWidget(spinZA, 1, 1);
    mirrorLayout->addWidget(labelZC, 2, 0);
    mirrorLayout->addWidget(spinZC, 3, 0);
    QLabel *mirrorCenter = new QLabel(QString::fromUtf8("○\n平面圆镜"), this);
    mirrorCenter->setAlignment(Qt::AlignCenter);
    mirrorCenter->setMinimumSize(92, 60);
    mirrorLayout->addWidget(mirrorCenter, 2, 1, 2, 1);
    mirrorLayout->addWidget(labelZD, 2, 2);
    mirrorLayout->addWidget(spinZD, 3, 2);
    mirrorLayout->addWidget(labelZB, 4, 1);
    mirrorLayout->addWidget(spinZB, 5, 1);

    QLabel *mirrorInfo = new QLabel(QString::fromUtf8(
        "第1轮计算 δ1；调整 C 轴后重新输入下一轮 ABCD。后续先检查 |ZD-ZC| 是否收敛。"), this);
    mirrorInfo->setWordWrap(true);
    mirrorLayout->addWidget(mirrorInfo, 6, 0, 1, 3);

    // CD 可接受误差放在左侧，紧邻每轮 Z 值输入。
    spinTolerance = new QDoubleSpinBox(this);
    spinTolerance->setDecimals(6);
    spinTolerance->setRange(0.0, 1000.0);
    spinTolerance->setSingleStep(0.001);
    spinTolerance->setSuffix(QString::fromUtf8(" mm"));
    spinTolerance->setFixedWidth(96);
    spinTolerance->setValue(0.002);
    QLabel *toleranceLabel = new QLabel(QString::fromUtf8("CD 可接受误差："), this);
    toleranceLabel->setToolTip(QString::fromUtf8("当 |ZD-ZC| ≤ 此值时，认为 C 轴微调已收敛。"));
    spinTolerance->setToolTip(QString::fromUtf8("用户可自定义。默认 0.002 mm；判断条件为 |ZD-ZC| ≤ 误差。"));
    mirrorLayout->addWidget(toleranceLabel, 7, 0, 1, 2);
    mirrorLayout->addWidget(spinTolerance, 7, 2);

    leftLayout->addWidget(mirrorGroup);

    // 2. 直径
    diameterGroup = new QGroupBox(QString::fromUtf8("2. ABCD 四点直径测量（偏心计算）"), this);
    QGridLayout *diameterLayout = new QGridLayout(diameterGroup);
    diameterLayout->setHorizontalSpacing(8);
    diameterLayout->setVerticalSpacing(6);

    spinDiameterA = new QDoubleSpinBox(this);
    spinDiameterB = new QDoubleSpinBox(this);
    spinDiameterC = new QDoubleSpinBox(this);
    spinDiameterD = new QDoubleSpinBox(this);
    for (QDoubleSpinBox *box : {spinDiameterA, spinDiameterB, spinDiameterC, spinDiameterD})
    {
        box->setDecimals(6);
        box->setRange(-100000.0, 100000.0);
        box->setSingleStep(0.001);
        box->setSuffix(QString::fromUtf8(" mm"));
        box->setFixedWidth(96);
    }

    spinDiameterA->setValue(180.447400);
    spinDiameterB->setValue(180.438200);
    spinDiameterC->setValue(180.444000);
    spinDiameterD->setValue(180.458600);

    QLabel *labelDA = new QLabel(QString::fromUtf8("A 点"), this);
    QLabel *labelDB = new QLabel(QString::fromUtf8("B 点"), this);
    QLabel *labelDC = new QLabel(QString::fromUtf8("C 点"), this);
    QLabel *labelDD = new QLabel(QString::fromUtf8("D 点"), this);
    for (QLabel *label : {labelDA, labelDB, labelDC, labelDD}) label->setAlignment(Qt::AlignCenter);

    diameterLayout->addWidget(labelDA, 0, 1);
    diameterLayout->addWidget(spinDiameterA, 1, 1);
    diameterLayout->addWidget(labelDC, 2, 0);
    diameterLayout->addWidget(spinDiameterC, 3, 0);
    QLabel *diameterCenter = new QLabel(QString::fromUtf8("○\n直径测量"), this);
    diameterCenter->setAlignment(Qt::AlignCenter);
    diameterCenter->setMinimumSize(92, 60);
    diameterLayout->addWidget(diameterCenter, 2, 1, 2, 1);
    diameterLayout->addWidget(labelDD, 2, 2);
    diameterLayout->addWidget(spinDiameterD, 3, 2);
    diameterLayout->addWidget(labelDB, 4, 1);
    diameterLayout->addWidget(spinDiameterB, 5, 1);

    QLabel *diameterInfo = new QLabel(QString::fromUtf8(
        "Y2=(直径B-直径A)/4；X1=(直径C-直径D)/4。保留符号；左为 +X，下为 +Y。"), this);
    diameterInfo->setWordWrap(true);
    diameterLayout->addWidget(diameterInfo, 6, 0, 1, 3);
    centerLayout->addWidget(diameterGroup);

    // 4. 参数（包含五轴初始值）
    QGroupBox *paramGroup = new QGroupBox(QString::fromUtf8("3. 五轴机器人 / 计算参数"), this);
    QGridLayout *paramLayout = new QGridLayout(paramGroup);

    spinC0 = new QDoubleSpinBox(this);
    spinA0 = new QDoubleSpinBox(this);
    spinFinalDelta = new QDoubleSpinBox(this);
    spinTheta = new QDoubleSpinBox(this);
    for (QDoubleSpinBox *box : {spinC0, spinA0})
    {
        box->setDecimals(6);
        box->setRange(-3600.0, 3600.0);
        box->setSuffix(QString::fromUtf8(" °"));
        box->setFixedWidth(80);
    }
    spinFinalDelta->setDecimals(6); spinFinalDelta->setRange(-3600.0, 3600.0); spinFinalDelta->setSuffix(QString::fromUtf8(" °")); spinFinalDelta->setFixedWidth(80); 
	//spinFinalDelta->setReadOnly(true); spinFinalDelta->setButtonSymbols(QAbstractSpinBox::NoButtons); 
	spinFinalDelta->setToolTip(QString::fromUtf8("最终累计 δ：默认取 C 轴迭代累计值，也可手动修改；修改后自动刷新 C1、X2、Y3、X3、Y4 及总偏差。"));
    spinTheta->setDecimals(6); spinTheta->setRange(-360.0, 360.0); spinTheta->setSuffix(QString::fromUtf8(" °")); spinTheta->setFixedWidth(80); 
	//spinTheta->setReadOnly(true); spinTheta->setButtonSymbols(QAbstractSpinBox::NoButtons); 
	spinTheta->setToolTip(QString::fromUtf8("θ：默认由最后一轮 AB 计算，也可手动修改；修改后自动更新 Y1=H×sinθ、A1 及总偏差。"));
    spinC0->setValue(177.900000);
    spinA0->setValue(0.002000);

    spinRadius = new QDoubleSpinBox(this);
    spinH = new QDoubleSpinBox(this);
    spinY1Input = new QDoubleSpinBox(this);
    spinTrim = new QDoubleSpinBox(this);
    spinCOffset = new QDoubleSpinBox(this);
    spinDOffset = new QDoubleSpinBox(this);

    spinRadius->setDecimals(6); spinRadius->setRange(0.0, 1000000.0); spinRadius->setSuffix(QString::fromUtf8(" mm")); spinRadius->setFixedWidth(80); spinRadius->setValue(85.000000);
    spinH->setDecimals(6); spinH->setRange(-1000000.0, 1000000.0); spinH->setSuffix(QString::fromUtf8(" mm")); spinH->setFixedWidth(80); spinH->setValue(95.000000);
    spinY1Input->setDecimals(6); spinY1Input->setRange(-1000000.0, 1000000.0); spinY1Input->setSuffix(QString::fromUtf8(" mm")); spinY1Input->setFixedWidth(80); spinY1Input->setValue(0.045265);
    spinTrim->setDecimals(6); spinTrim->setRange(-1000000.0, 1000000.0); spinTrim->setSuffix(QString::fromUtf8(" mm")); spinTrim->setFixedWidth(80); spinTrim->setValue(0.151);
    spinCOffset->setDecimals(6); spinCOffset->setRange(-1000000.0, 1000000.0); spinCOffset->setSuffix(QString::fromUtf8(" mm")); spinCOffset->setFixedWidth(80); spinCOffset->setValue(0.0);
    spinDOffset->setDecimals(6); spinDOffset->setRange(-1000000.0, 1000000.0); spinDOffset->setSuffix(QString::fromUtf8(" mm")); spinDOffset->setFixedWidth(80); spinDOffset->setValue(0.0);
    spinCOffset->setToolTip(QString::fromUtf8("C偏移量：输入C侧实测偏移值。程序按 E'=(C-D)/2 自动计算法向偏心。"));
    spinDOffset->setToolTip(QString::fromUtf8("D偏移量：输入D侧实测偏移值。程序按 E'=(C-D)/2 自动计算法向偏心。"));

    // 6 列布局：3 组“label + QDoubleSpinBox”，充分利用横向空间。
    paramLayout->addWidget(new QLabel(QString::fromUtf8("C0:"), this), 0, 0, Qt::AlignCenter); paramLayout->addWidget(spinC0, 0, 1); paramLayout->addWidget(new QLabel(QString::fromUtf8("最终δ:"), this), 0, 2, Qt::AlignCenter); paramLayout->addWidget(spinFinalDelta, 0, 3); paramLayout->addWidget(new QLabel(QString::fromUtf8("C偏移量:"), this), 0, 4, Qt::AlignCenter); paramLayout->addWidget(spinCOffset, 0, 5);
    paramLayout->addWidget(new QLabel(QString::fromUtf8("A0:"), this), 1, 0, Qt::AlignCenter); paramLayout->addWidget(spinA0, 1, 1); paramLayout->addWidget(new QLabel(QString::fromUtf8("θ:"), this), 1, 2, Qt::AlignCenter); paramLayout->addWidget(spinTheta, 1, 3); paramLayout->addWidget(new QLabel(QString::fromUtf8("D偏移量:"), this), 1, 4, Qt::AlignCenter); paramLayout->addWidget(spinDOffset, 1, 5);
    paramLayout->addWidget(new QLabel(QString::fromUtf8("圆镜半径R:"), this), 2, 0, Qt::AlignCenter); paramLayout->addWidget(spinRadius, 2, 1); paramLayout->addWidget(new QLabel(QString::fromUtf8("H:"), this), 2, 2, Qt::AlignCenter); paramLayout->addWidget(spinH, 2, 3);
    paramLayout->addWidget(new QLabel(QString::fromUtf8("Y1(H*sinθ,可修改):"), this), 3, 0, Qt::AlignCenter); paramLayout->addWidget(spinY1Input, 3, 1); paramLayout->addWidget(new QLabel(QString::fromUtf8("裁剪量E(A点):"), this), 3, 2, Qt::AlignCenter); paramLayout->addWidget(spinTrim, 3, 3);
    centerLayout->addWidget(paramGroup);

    // C轴迭代微调（紧挨步骤1下方）
    QGroupBox *iterGroup = new QGroupBox(QString::fromUtf8("C轴迭代过程"), this);
    QGridLayout *iterLayout = new QGridLayout(iterGroup);
    labelCDirection = new QLabel(this);
    labelCDirection->setFrameShape(QFrame::StyledPanel);
    labelCDirection->setMinimumHeight(26);
    labelIteration = createValueLabel(QString::fromUtf8("第 1 轮"));
    labelCdError = createValueLabel(QString::fromUtf8("--"));
    labelStatus = new QLabel(QString::fromUtf8("请输入第1轮 ABCD Z 值，然后点击“计算本轮”。"), this);
    labelStatus->setWordWrap(true);
    labelStatus->setFrameShape(QFrame::StyledPanel);
    labelStatus->setMinimumHeight(38);

    tableDeltaHistory = new QTableWidget(0, 8, this);
    tableDeltaHistory->setHorizontalHeaderLabels(QStringList()
        << QString::fromUtf8("轮次")
        << QString::fromUtf8("A") << QString::fromUtf8("B")
        << QString::fromUtf8("C") << QString::fromUtf8("D")
        << QString::fromUtf8("δi") << QString::fromUtf8("方向")
        << QString::fromUtf8("累计 δ"));
    tableDeltaHistory->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tableDeltaHistory->verticalHeader()->setVisible(false);
    tableDeltaHistory->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableDeltaHistory->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableDeltaHistory->setSelectionMode(QAbstractItemView::SingleSelection);
    tableDeltaHistory->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    tableDeltaHistory->setMaximumHeight(160);
    tableDeltaHistory->setContextMenuPolicy(Qt::CustomContextMenu);
    tableDeltaHistory->setToolTip(QString::fromUtf8("双击某行可载入该轮 ABCD 进行修改；选中某轮后右键可删除该轮及其之后的全部轮次。"));

    btnMeasure = new QPushButton(QString::fromUtf8("计算本轮"), this);
    btnMeasure->setMinimumHeight(34);

    spinManualDelta = new QDoubleSpinBox(this);
    spinManualDelta->setDecimals(6);
    spinManualDelta->setRange(0.0, 3600.0);
    spinManualDelta->setSingleStep(0.01);
    spinManualDelta->setSuffix(QString::fromUtf8(" °"));
    spinManualDelta->setFixedWidth(96);
    comboManualDirection = new QComboBox(this);
    comboManualDirection->addItem(QString::fromUtf8("顺时针"));
    comboManualDirection->addItem(QString::fromUtf8("逆时针"));
    btnManualDelta = new QPushButton(QString::fromUtf8("手动记录本轮 δ"), this);
    btnManualDelta->setToolTip(QString::fromUtf8("本轮若忘记记录 ABCD Z 值，可直接填写实际 C 轴旋转方向和角度 δi。"));

    iterLayout->addWidget(new QLabel(QString::fromUtf8("当前轮次："), this), 0, 0);
    iterLayout->addWidget(labelIteration, 0, 1);
    iterLayout->addWidget(new QLabel(QString::fromUtf8("|ZD-ZC|："), this), 0, 2);
    iterLayout->addWidget(labelCdError, 0, 3);
    iterLayout->addWidget(new QLabel(QString::fromUtf8("本轮方向："), this), 1, 0);
    iterLayout->addWidget(labelCDirection, 1, 1, 1, 3);
    iterLayout->addWidget(labelStatus, 2, 0, 1, 4);
    iterLayout->addWidget(tableDeltaHistory, 3, 0, 1, 4);

    QHBoxLayout *manualLayout = new QHBoxLayout();
    manualLayout->addWidget(new QLabel(QString::fromUtf8("漏记时手动补录："), this));
    manualLayout->addWidget(comboManualDirection);
    manualLayout->addWidget(spinManualDelta);
    manualLayout->addWidget(btnManualDelta);
    iterLayout->addLayout(manualLayout, 4, 0, 1, 4);

    QHBoxLayout *iterBtns = new QHBoxLayout();
    iterBtns->addStretch();
    iterBtns->addWidget(btnMeasure);
    iterLayout->addLayout(iterBtns, 5, 0, 1, 4);
    leftLayout->addWidget(iterGroup);
    leftLayout->addStretch();

    // 6. 输出
    QGroupBox *resultGroup = new QGroupBox(QString::fromUtf8("4. 收敛后的结果"), this);
    QGridLayout *resultLayout = new QGridLayout(resultGroup);
    spinC1Result = new QDoubleSpinBox(this); spinC1Result->setDecimals(displayPrecision); spinC1Result->setRange(-1.0, 360.0); spinC1Result->setSpecialValueText(QString::fromUtf8("--")); spinC1Result->setSuffix(QString::fromUtf8(" °")); spinC1Result->setReadOnly(true); spinC1Result->setButtonSymbols(QAbstractSpinBox::NoButtons); spinC1Result->setFixedWidth(110); spinC1Result->setValue(-1.0); spinC1Result->setToolTip(QString::fromUtf8("C1 计算结果，只读；可选中数值后复制。"));
    spinA1Result = new QDoubleSpinBox(this); spinA1Result->setDecimals(displayPrecision); spinA1Result->setRange(-3601.0, 3600.0); spinA1Result->setSpecialValueText(QString::fromUtf8("--")); spinA1Result->setValue(-3601.0); spinA1Result->setSuffix(QString::fromUtf8(" °")); spinA1Result->setReadOnly(true); spinA1Result->setButtonSymbols(QAbstractSpinBox::NoButtons); spinA1Result->setFixedWidth(110); spinA1Result->setToolTip(QString::fromUtf8("A1 计算结果，只读；可选中数值后复制。"));
    labelY1 = createValueLabel(); labelY2 = createValueLabel(); labelY3 = createValueLabel(); labelY4 = createValueLabel();
    labelX1 = createValueLabel(); labelX2 = createValueLabel(); labelX3 = createValueLabel(); labelYTotal = createValueLabel(); labelXTotal = createValueLabel();

    resultLayout->addWidget(new QLabel(QString::fromUtf8("C1："), this), 0, 0, Qt::AlignCenter); resultLayout->addWidget(spinC1Result, 0, 1); resultLayout->addWidget(new QLabel(QString::fromUtf8("A1："), this), 0, 2, Qt::AlignCenter); resultLayout->addWidget(spinA1Result, 0, 3);
    resultLayout->addWidget(new QLabel(QString::fromUtf8("Y1："), this), 1, 0, Qt::AlignCenter); resultLayout->addWidget(labelY1, 1, 1); resultLayout->addWidget(new QLabel(QString::fromUtf8("X1："), this), 1, 2, Qt::AlignCenter); resultLayout->addWidget(labelX1, 1, 3);
    resultLayout->addWidget(new QLabel(QString::fromUtf8("Y2："), this), 2, 0, Qt::AlignCenter); resultLayout->addWidget(labelY2, 2, 1); resultLayout->addWidget(new QLabel(QString::fromUtf8("X2："), this), 2, 2, Qt::AlignCenter); resultLayout->addWidget(labelX2, 2, 3);
    resultLayout->addWidget(new QLabel(QString::fromUtf8("Y3："), this), 3, 0, Qt::AlignCenter); resultLayout->addWidget(labelY3, 3, 1); resultLayout->addWidget(new QLabel(QString::fromUtf8("X3："), this), 3, 2, Qt::AlignCenter); resultLayout->addWidget(labelX3, 3, 3);
    resultLayout->addWidget(new QLabel(QString::fromUtf8("Y4："), this), 4, 0, Qt::AlignCenter); resultLayout->addWidget(labelY4, 4, 1);

    QFrame *line = new QFrame(this); line->setFrameShape(QFrame::HLine); line->setFrameShadow(QFrame::Sunken);
    resultLayout->addWidget(line, 5, 0, 1, 4);
    QLabel *yTitle = new QLabel(QString::fromUtf8("Y 总偏差："), this);
    QLabel *xTitle = new QLabel(QString::fromUtf8("X 总偏差："), this);
    QFont totalFont; totalFont.setPointSize(12); totalFont.setBold(true);
    yTitle->setFont(totalFont); xTitle->setFont(totalFont); labelYTotal->setFont(totalFont); labelXTotal->setFont(totalFont);
    resultLayout->addWidget(yTitle, 6, 0); resultLayout->addWidget(labelYTotal, 6, 1);
    resultLayout->addWidget(xTitle, 6, 2); resultLayout->addWidget(labelXTotal, 6, 3);
    btnCalculateOffset = new QPushButton(QString::fromUtf8("计算偏移值"), this);
    btnCalculateOffset->setMinimumHeight(36);
	btnCalculateOffset->setFixedWidth(100);
    resultLayout->addWidget(btnCalculateOffset, 7, 2, 1, 2,Qt::AlignRight);
    centerLayout->addWidget(resultGroup);

    connect(btnMeasure, &QPushButton::clicked, this, &MainWindow::onMeasureClicked);
    connect(btnManualDelta, &QPushButton::clicked, this, &MainWindow::onManualDeltaClicked);
    connect(btnCalculateOffset, &QPushButton::clicked, this, &MainWindow::onCalculateOffsetClicked);
    connect(spinZC, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::updateCDirectionDisplay);
    connect(spinZD, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::updateCDirectionDisplay);
    connect(spinFinalDelta, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onFinalDeltaChanged);
    connect(spinTheta, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onThetaChanged);
    connect(spinC0, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onParameterChanged);
    connect(spinA0, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onParameterChanged);
    connect(spinY1Input, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onParameterChanged);
    connect(spinTrim, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onParameterChanged);
    connect(spinCOffset, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onParameterChanged);
    connect(spinDOffset, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onParameterChanged);
    connect(spinH, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onHChanged);
    connect(spinRadius, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onRadiusChanged);
    connect(tableDeltaHistory, &QTableWidget::cellDoubleClicked, this, &MainWindow::onHistoryCellDoubleClicked);
    connect(tableDeltaHistory, &QTableWidget::customContextMenuRequested, this, &MainWindow::onHistoryContextMenuRequested);

    updateCDirectionDisplay();
    resetIterationState();
    firstZA=spinZA->value(); firstZB=spinZB->value(); firstZC=spinZC->value(); firstZD=spinZD->value();
    firstDiameterA=spinDiameterA->value(); firstDiameterB=spinDiameterB->value(); firstDiameterC=spinDiameterC->value(); firstDiameterD=spinDiameterD->value();
    firstC0=spinC0->value(); firstA0=spinA0->value(); firstR=spinRadius->value(); firstH=spinH->value(); firstY1Input=spinY1Input->value(); firstE=spinTrim->value(); firstCOffset=spinCOffset->value(); firstDOffset=spinDOffset->value(); firstTolerance=spinTolerance->value(); firstRoundSnapshotValid=true;

    // 用户要求窗体“长”设为 1024；这里按宽度 1024，高度随内容自适应。
    centralWidget->adjustSize();
    resize(1024, centralWidget->sizeHint().height() + 18);
    setMinimumWidth(1024);
    setMaximumWidth(1024);
}

void MainWindow::updateCDirectionDisplay()
{
    if (spinZD->value() >= spinZC->value())
        labelCDirection->setText(QString::fromUtf8("逆时针（ZD ≥ ZC）"));
    else
        labelCDirection->setText(QString::fromUtf8("顺时针（ZD < ZC）"));
}

void MainWindow::applyPrecisionToInputs()
{
    const QList<QDoubleSpinBox*> boxes = {
        spinZA, spinZB, spinZC, spinZD,
        spinDiameterA, spinDiameterB, spinDiameterC, spinDiameterD,
        spinC0, spinA0, spinRadius, spinH, spinY1Input, spinTrim,
        spinCOffset, spinDOffset, spinTolerance, spinManualDelta, spinFinalDelta, spinTheta, spinC1Result, spinA1Result
    };
    for (QDoubleSpinBox *box : boxes)
    {
        if (box) box->setDecimals(displayPrecision);
    }
}

void MainWindow::onPrecisionChanged(int value)
{
    displayPrecision = value;
    applyPrecisionToInputs();
    rebuildHistoryTable();
    if (converged) showFinalResult();
}

void MainWindow::resetIterationState()
{
    iterationCount = 0;
    deltaTotal = 0.0;
    signedDeltaTotal = 0.0;
    converged = false;
    historyEditRow = -1;
    iterationHistory.clear();
    tableDeltaHistory->setRowCount(0);
    labelIteration->setText(QString::fromUtf8("第 1 轮"));
    labelCdError->setText(QString::fromUtf8("--"));
    labelStatus->setText(QString::fromUtf8("请输入第1轮 ABCD Z 值，然后点击“计算本轮”。"));
    btnMeasure->setEnabled(true);
    btnMeasure->setText(QString::fromUtf8("计算本轮"));
    btnManualDelta->setEnabled(true);
    spinManualDelta->setValue(0.0);
    diameterGroup->setEnabled(false);
    btnCalculateOffset->setEnabled(false);

    spinFinalDelta->setValue(0.0); spinTheta->setValue(0.0); spinC1Result->setValue(-1.0); spinA1Result->setValue(-3601.0);

    for (QLabel *label : {
                          labelY1, labelY2, labelY3, labelY4, labelX1, labelX2, labelX3,
                          labelYTotal, labelXTotal})
        label->setText(QString::fromUtf8("--"));
}

void MainWindow::onResetIterationClicked()
{
    // “重新开始”恢复到当前基准值；导入成功后，导入值会成为新的基准值。
    if (firstRoundSnapshotValid)
    {
        spinZA->setValue(firstZA);
        spinZB->setValue(firstZB);
        spinZC->setValue(firstZC);
        spinZD->setValue(firstZD);

        spinDiameterA->setValue(firstDiameterA);
        spinDiameterB->setValue(firstDiameterB);
        spinDiameterC->setValue(firstDiameterC);
        spinDiameterD->setValue(firstDiameterD);

        spinC0->setValue(firstC0);
        spinA0->setValue(firstA0);
        spinRadius->setValue(firstR);
        spinH->setValue(firstH);
        spinY1Input->setValue(firstY1Input);
        spinTrim->setValue(firstE);
        spinCOffset->setValue(firstCOffset);
        spinDOffset->setValue(firstDOffset);
        spinTolerance->setValue(firstTolerance);
    }

    resetIterationState();
    updateCDirectionDisplay();
    labelStatus->setText(QString::fromUtf8("已重新开始，并恢复到当前基准输入值。请确认后点击“计算本轮”。"));
}

void MainWindow::appendHistoryRow(const IterationRecord &record)
{
    iterationHistory.append(record);
    rebuildHistoryTable();
}

void MainWindow::rebuildHistoryTable()
{
    tableDeltaHistory->setRowCount(0);
    for (int i = 0; i < iterationHistory.size(); ++i)
    {
        const IterationRecord &record = iterationHistory.at(i);
        const int row = tableDeltaHistory->rowCount();
        tableDeltaHistory->insertRow(row);
        tableDeltaHistory->setItem(row, 0, new QTableWidgetItem(QString::fromUtf8("第") + QString::number(record.round) + QString::fromUtf8("轮")));
        tableDeltaHistory->setItem(row, 1, new QTableWidgetItem(QString::number(record.zA, 'f', displayPrecision)));
        tableDeltaHistory->setItem(row, 2, new QTableWidgetItem(QString::number(record.zB, 'f', displayPrecision)));
        tableDeltaHistory->setItem(row, 3, new QTableWidgetItem(QString::number(record.zC, 'f', displayPrecision)));
        tableDeltaHistory->setItem(row, 4, new QTableWidgetItem(QString::number(record.zD, 'f', displayPrecision)));
        tableDeltaHistory->setItem(row, 5, new QTableWidgetItem(
            record.hasDelta
                ? (QString::fromUtf8("δ") + QString::number(record.round) + QString::fromUtf8(" = ") + QString::number(record.signedDelta, 'f', displayPrecision) + QString::fromUtf8(" °"))
                : QString::fromUtf8("--")));
        tableDeltaHistory->setItem(row, 6, new QTableWidgetItem(
            record.hasDelta
                ? (directionText(record.clockwise) + (record.manual ? QString::fromUtf8("（手动）") : QString()))
                : QString::fromUtf8("CD 已收敛")));
        tableDeltaHistory->setItem(row, 7, new QTableWidgetItem(QString::number(record.cumulativeDelta, 'f', displayPrecision) + QString::fromUtf8(" °")));
    }
    if (!converged) spinFinalDelta->setValue(signedDeltaTotal);
}

void MainWindow::truncateHistoryAfter(int keepRow)
{
    if (keepRow < -1)
        keepRow = -1;
    while (iterationHistory.size() > keepRow + 1)
        iterationHistory.removeLast();

    signedDeltaTotal = 0.0;
    deltaTotal = 0.0;
    for (const IterationRecord &r : iterationHistory)
    {
        if (r.hasDelta)
        {
            signedDeltaTotal += r.signedDelta;
            deltaTotal += std::abs(r.signedDelta);
        }
    }
    iterationCount = iterationHistory.size();
    converged = false;
    rebuildHistoryTable();
}

void MainWindow::onHistoryCellDoubleClicked(int row, int column)
{
    Q_UNUSED(column);
    if (row < 0 || row >= iterationHistory.size())
        return;

    const IterationRecord &r = iterationHistory.at(row);
    spinZA->setValue(r.zA);
    spinZB->setValue(r.zB);
    spinZC->setValue(r.zC);
    spinZD->setValue(r.zD);

    // 双击第 i 行：载入该轮 ABCD。下一次“计算本轮”直接重新计算并更新第 i 行。
    // 更新第 i 行时保留后续所有轮次数据，并重新计算各行累计 δ。
    historyEditRow = row;
    btnMeasure->setEnabled(true);
    btnManualDelta->setEnabled(true);
    labelIteration->setText(QString::fromUtf8("编辑第 ") + QString::number(row + 1) + QString::fromUtf8(" 轮"));
    labelStatus->setText(QString::fromUtf8("已载入第 ") + QString::number(row + 1) +
                         QString::fromUtf8(" 轮 ABCD。修改后点击“计算本轮”，将更新该轮 δ") +
                         QString::number(row + 1) + QString::fromUtf8("，后续轮次数据会保留。"));
}

void MainWindow::showStep1Result()
{
    if (!converged) return;
    InputData in;
    if (!iterationHistory.isEmpty())
    {
        const IterationRecord &last = iterationHistory.last();
        in.zA=last.zA; in.zB=last.zB; in.zC=last.zC; in.zD=last.zD;
    }
    else
    {
        in.zA=spinZA->value(); in.zB=spinZB->value(); in.zC=spinZC->value(); in.zD=spinZD->value();
    }
    in.C0=spinC0->value(); in.A0=spinA0->value(); in.R=spinRadius->value(); in.Y1Input=spinY1Input->value();
    in.E=spinTrim->value();
    in.cOffset=spinCOffset->value();
    in.dOffset=spinDOffset->value();
    in.delta=signedDeltaTotal;
    const ResultData r=Calculator::calculateFinal(in);
    if(!r.valid) return;
    { QSignalBlocker b1(spinFinalDelta); QSignalBlocker b2(spinTheta); spinFinalDelta->setValue(signedDeltaTotal); spinTheta->setValue(r.theta); }
    showFinalResult();
    labelY1->setText(QString::number(r.Y1,'f',displayPrecision)+QString::fromUtf8(" mm"));
    labelY3->setText(QString::number(r.Y3,'f',displayPrecision)+QString::fromUtf8(" mm"));
    labelX2->setText(QString::number(r.X2,'f',displayPrecision)+QString::fromUtf8(" mm"));
    labelX3->setText(QString::number(r.X3,'f',displayPrecision)+QString::fromUtf8(" mm"));
    labelY4->setText(QString::number(r.Y4,'f',displayPrecision)+QString::fromUtf8(" mm"));
}

void MainWindow::onMeasureClicked()
{
    const int rowToUpdate = historyEditRow;
    const bool editingExistingRow = (rowToUpdate >= 0 && rowToUpdate < iterationHistory.size());

    const double zA = spinZA->value();
    const double zB = spinZB->value();
    const double zC = spinZC->value();
    const double zD = spinZD->value();
    const double cdError = std::abs(zD - zC);
    const double tolerance = spinTolerance->value();

    labelCdError->setText(QString::number(cdError, 'f', displayPrecision) + QString::fromUtf8(" mm"));

    // 双击历史第 i 轮后，本次“计算本轮”只更新第 i 轮，绝不删除后续轮次。
    // 后续各轮的 δi 保持原值，但其“累计 δ”会根据新的第 i 轮结果重新顺推。
    if (editingExistingRow)
    {
        IterationRecord rec = iterationHistory.at(rowToUpdate);
        rec.round = rowToUpdate + 1;
        rec.zA = zA; rec.zB = zB; rec.zC = zC; rec.zD = zD;
        rec.manual = false;

        // 第1轮始终计算 δ1；第2轮及以后若 CD 已收敛，则该轮不新增 δi。
        if (rowToUpdate > 0 && cdError <= tolerance)
        {
            rec.signedDelta = 0.0;
            rec.clockwise = (zD < zC);
            rec.hasDelta = false;
        }
        else
        {
            double delta = 0.0;
            CRotateDirection direction;
            QString error;
            if (!Calculator::calculateDelta(zA, zB, zC, zD, delta, direction, error))
            {
                QMessageBox::warning(this, QString::fromUtf8("计算错误"), error);
                return;
            }

            rec.clockwise = (direction == CRotateDirection::Clockwise);
			rec.signedDelta = rec.clockwise ? std::abs(delta) : -std::abs(delta); // 逆时针 -，顺时针 +
            rec.hasDelta = true;
        }

        iterationHistory[rowToUpdate] = rec;

        // 保留后面的轮次，只重新计算全部累计值。
        signedDeltaTotal = 0.0;
        deltaTotal = 0.0;
        for (int i = 0; i < iterationHistory.size(); ++i)
        {
            IterationRecord &r = iterationHistory[i];
            r.round = i + 1;
            if (r.hasDelta)
            {
                signedDeltaTotal += r.signedDelta;
                deltaTotal += std::abs(r.signedDelta);
            }
            r.cumulativeDelta = signedDeltaTotal;
        }
            iterationCount = iterationHistory.size();

        // 是否收敛仍以当前历史最后一轮的 CD 测量为准。
        converged = false;
        if (!iterationHistory.isEmpty())
        {
            const IterationRecord &last = iterationHistory.last();
            converged = (std::abs(last.zD - last.zC) <= tolerance && !last.hasDelta);
        }

        historyEditRow = -1;
        rebuildHistoryTable();

        if (converged)
        {
            const IterationRecord &last = iterationHistory.last();
            const double R = spinRadius->value();
            if (R > 0.0)
            {
                const double v = (last.zA - last.zB) / (2.0 * R);
                if (v >= -1.0 && v <= 1.0)
                {
                    const double thetaRad = std::asin(v);
                    spinY1Input->setValue(spinH->value() * std::sin(thetaRad));
                }
            }
            labelIteration->setText(QString::fromUtf8("已收敛"));
            labelStatus->setText(QString::fromUtf8("已更新该轮 ABCD/δ，后续轮次数据保持不变；累计 δ 已重新计算。"));
            btnMeasure->setEnabled(false);
            btnManualDelta->setEnabled(false);
            diameterGroup->setEnabled(true);
            btnCalculateOffset->setEnabled(true);
            showStep1Result();
        }
        else
        {
            labelIteration->setText(QString::fromUtf8("第 ") + QString::number(iterationHistory.size() + 1) + QString::fromUtf8(" 轮"));
            labelStatus->setText(QString::fromUtf8("已更新第 ") + QString::number(rowToUpdate + 1) +
                                 QString::fromUtf8(" 轮，后续轮次未删除；所有累计 δ 已重新计算。"));
            btnMeasure->setEnabled(true);
            btnManualDelta->setEnabled(true);
            diameterGroup->setEnabled(false);
            btnCalculateOffset->setEnabled(false);
        }
        return;
    }

    // 第1轮：无论残差如何，先根据 ABCD 计算 δ1。
    if (iterationHistory.isEmpty())
    {
        double delta = 0.0;
        CRotateDirection direction;
        QString error;
        if (!Calculator::calculateDelta(zA, zB, zC, zD, delta, direction, error))
        {
            QMessageBox::warning(this, QString::fromUtf8("计算错误"), error);
            return;
        }

        const bool clockwise = direction == CRotateDirection::Clockwise;

        const double signedDelta = clockwise ? std::abs(delta) : -std::abs(delta); // 逆时针 -，顺时针 +
        deltaTotal += std::abs(delta);
        signedDeltaTotal += signedDelta;
    
        IterationRecord rec;
        rec.round = 1; rec.zA = zA; rec.zB = zB; rec.zC = zC; rec.zD = zD;
        rec.signedDelta = signedDelta; rec.cumulativeDelta = signedDeltaTotal;
        rec.clockwise = clockwise; rec.manual = false; rec.hasDelta = true;
        appendHistoryRow(rec);
        iterationCount = iterationHistory.size();

        labelIteration->setText(QString::fromUtf8("第 2 轮"));
        labelStatus->setText(QString::fromUtf8("δ1 已计算并记录本轮 ABCD。请按 δ1 调整 C 轴，重新测量并输入下一轮 ABCD，再点击“计算本轮”。"));
        btnMeasure->setText(QString::fromUtf8("计算本轮"));
        return;
    }

    // 第2轮及以后：每一次点击都必须先记录当前轮 ABCD。
    // 若 CD 已收敛，本轮只作为“收敛测量轮”记录，不产生新的 δi。
    if (cdError <= tolerance)
    {
        IterationRecord rec;
        rec.round = iterationHistory.size() + 1;
        rec.zA = zA; rec.zB = zB; rec.zC = zC; rec.zD = zD;
        rec.signedDelta = 0.0; rec.cumulativeDelta = signedDeltaTotal;
        rec.clockwise = (zD < zC); rec.manual = false; rec.hasDelta = false;
        appendHistoryRow(rec);
        iterationCount = iterationHistory.size();
        converged = true;

        // 收敛后使用最后一轮 AB 计算 θ，再由 Y1 = H * sin(θ) 给出建议值。
        const double R = spinRadius->value();
        if (R > 0.0)
        {
            const double v = (zA - zB) / (2.0 * R);
            if (v >= -1.0 && v <= 1.0)
            {
                const double thetaRad = std::asin(v);
                spinY1Input->setValue(spinH->value() * std::sin(thetaRad));
            }
        }

        labelIteration->setText(QString::fromUtf8("已收敛"));
        labelStatus->setText(QString::fromUtf8("CD 已收敛；最后一轮 ABCD 已记录。已按最后一轮 AB 和 H 计算 Y1（可手动修改）。步骤1结果已更新，可继续步骤2后计算最终偏移。"));
        btnMeasure->setEnabled(false);
        btnManualDelta->setEnabled(false);
        diameterGroup->setEnabled(true);
        btnCalculateOffset->setEnabled(true);
        showStep1Result();
        return;
    }

    // 尚未收敛：由当前 ABCD 计算新的 δi，并记录该轮 ABCD。
    double delta = 0.0;
    CRotateDirection direction;
    QString error;
    if (!Calculator::calculateDelta(zA, zB, zC, zD, delta, direction, error))
    {
        QMessageBox::warning(this, QString::fromUtf8("计算错误"), error);
        return;
    }

    const bool clockwise = direction == CRotateDirection::Clockwise;
    const double signedDelta = clockwise ? delta : -delta; // 逆时针 -，顺时针 +
    deltaTotal += std::abs(delta);
    signedDeltaTotal += signedDelta;

    IterationRecord rec;
    rec.round = iterationHistory.size() + 1;
    rec.zA = zA; rec.zB = zB; rec.zC = zC; rec.zD = zD;
    rec.signedDelta = signedDelta; rec.cumulativeDelta = signedDeltaTotal;
    rec.clockwise = clockwise; rec.manual = false; rec.hasDelta = true;
    appendHistoryRow(rec);
    iterationCount = iterationHistory.size();

    labelIteration->setText(QString::fromUtf8("第 ") + QString::number(iterationCount + 1) + QString::fromUtf8(" 轮"));
    labelStatus->setText(QString::fromUtf8("|ZD-ZC| 超过允许误差，本轮 ABCD 和新的 δ 已记录。请继续调整 C 轴并测量下一轮 ABCD。"));
}

void MainWindow::onManualDeltaClicked()
{
    if (converged)
    {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("步骤1已经收敛，无需继续补录 δ。"));
        return;
    }

    const double delta = spinManualDelta->value();
    if (delta <= 0.0)
    {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("请输入大于 0 的手动旋转角度 δi。"));
        return;
    }

    const bool clockwise = (comboManualDirection->currentIndex() == 0);

    // 手动补录代表本轮实际已经旋转的 C 轴角度；无需使用 ABCD Z 值计算。
    // 逆时针为 -δi，顺时针为 +δi。
    const double signedDelta = clockwise ? delta : -delta;
    if (historyEditRow >= 0)
    {
        truncateHistoryAfter(historyEditRow - 1);
        historyEditRow = -1;
    }
    deltaTotal += std::abs(delta);
    signedDeltaTotal += signedDelta;

    IterationRecord rec; rec.round=iterationHistory.size()+1; rec.zA=spinZA->value(); rec.zB=spinZB->value(); rec.zC=spinZC->value(); rec.zD=spinZD->value(); rec.signedDelta=signedDelta; rec.cumulativeDelta=signedDeltaTotal; rec.clockwise=clockwise; rec.manual=true; rec.hasDelta=true;
    appendHistoryRow(rec);
    iterationCount = iterationHistory.size();

    labelIteration->setText(QString::fromUtf8("第 ") + QString::number(iterationCount + 1) + QString::fromUtf8(" 轮"));
    labelCdError->setText(QString::fromUtf8("--"));
    labelStatus->setText(QString::fromUtf8("已手动补录本轮 C 轴旋转量。请进行下一轮 ABCD Z 测量，用 CD 误差判断是否收敛。"));
    btnMeasure->setText(QString::fromUtf8("计算本轮"));
    spinManualDelta->setValue(0.0);
}

void MainWindow::showFinalResult(bool showError)
{
    InputData in;
    if (!iterationHistory.isEmpty())
    {
        const IterationRecord &last = iterationHistory.last();
        in.zA = last.zA;
        in.zB = last.zB;
        in.zC = last.zC;
        in.zD = last.zD;
    }
    else
    {
        in.zA = spinZA->value();
        in.zB = spinZB->value();
        in.zC = spinZC->value();
        in.zD = spinZD->value();
    }
    in.diameterA = spinDiameterA->value();
    in.diameterB = spinDiameterB->value();
    in.diameterC = spinDiameterC->value();
    in.diameterD = spinDiameterD->value();
    in.C0 = spinC0->value();
    in.A0 = spinA0->value();
    in.R = spinRadius->value();
    in.Y1Input = spinY1Input->value();
    in.E = spinTrim->value();
    in.cOffset = spinCOffset->value();
    in.dOffset = spinDOffset->value();
    in.delta = spinFinalDelta->value();

    ResultData result = Calculator::calculateFinal(in);
    if (!result.valid)
    {
        if (showError) QMessageBox::warning(this, QString::fromUtf8("计算错误"), result.error);
        return;
    }

    result.theta = spinTheta->value(); result.A1 = in.A0 + result.theta;
    spinC1Result->setValue(result.C1); spinA1Result->setValue(result.A1);
    labelY1->setText(QString::number(result.Y1, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelY2->setText(QString::number(result.Y2, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelY3->setText(QString::number(result.Y3, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelX1->setText(QString::number(result.X1, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelX2->setText(QString::number(result.X2, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelX3->setText(QString::number(result.X3, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelY4->setText(QString::number(result.Y4, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelYTotal->setText(QString::number(result.Y, 'f', displayPrecision) + QString::fromUtf8(" mm"));
    labelXTotal->setText(QString::number(result.X, 'f', displayPrecision) + QString::fromUtf8(" mm"));
}


void MainWindow::onFinalDeltaChanged(double value)
{
    Q_UNUSED(value);
    showFinalResult(false);
}

void MainWindow::onThetaChanged(double value)
{
    const double thetaRad = value * 3.14159265358979323846 / 180.0;
    { QSignalBlocker blocker(spinY1Input); spinY1Input->setValue(spinH->value() * std::sin(thetaRad)); }
    showFinalResult(false);
}

void MainWindow::onParameterChanged(double value)
{
    Q_UNUSED(value);
    showFinalResult(false);
}

void MainWindow::onHChanged(double value)
{
    Q_UNUSED(value);
    const double thetaRad = spinTheta->value() * 3.14159265358979323846 / 180.0;
    { QSignalBlocker blocker(spinY1Input); spinY1Input->setValue(spinH->value() * std::sin(thetaRad)); }
    showFinalResult(false);
}

void MainWindow::onRadiusChanged(double value)
{
    Q_UNUSED(value);
    if (spinRadius->value() <= 0.0) { showFinalResult(false); return; }
    double zA = spinZA->value(); double zB = spinZB->value();
    if (!iterationHistory.isEmpty()) { zA = iterationHistory.last().zA; zB = iterationHistory.last().zB; }
    const double v = (zA - zB) / (2.0 * spinRadius->value());
    if (v >= -1.0 && v <= 1.0) { const double theta = std::asin(v) * 180.0 / 3.14159265358979323846; const double thetaRad = theta * 3.14159265358979323846 / 180.0; QSignalBlocker b1(spinTheta); QSignalBlocker b2(spinY1Input); spinTheta->setValue(theta); spinY1Input->setValue(spinH->value() * std::sin(thetaRad)); }
    showFinalResult(false);
}

void MainWindow::onHistoryContextMenuRequested(const QPoint &pos)
{
    int row = tableDeltaHistory->indexAt(pos).row();
    if (row < 0) row = tableDeltaHistory->currentRow();
    if (row < 0 || row >= iterationHistory.size()) return;
    tableDeltaHistory->selectRow(row);
    QMenu menu(this);
    QAction *deleteAction = menu.addAction(QString::fromUtf8("删除本轮及之后"));
    QAction *chosen = menu.exec(tableDeltaHistory->viewport()->mapToGlobal(pos));
    if (chosen != deleteAction) return;
    const int answer = QMessageBox::question(this, QString::fromUtf8("确认删除"), QString::fromUtf8("确定删除第 %1 轮及其之后的全部迭代数据吗？").arg(row + 1), QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;
    historyEditRow = -1;
    truncateHistoryAfter(row - 1);
    btnMeasure->setEnabled(true); btnManualDelta->setEnabled(true); diameterGroup->setEnabled(false); btnCalculateOffset->setEnabled(false); btnMeasure->setText(QString::fromUtf8("计算本轮"));
    labelIteration->setText(iterationHistory.isEmpty() ? QString::fromUtf8("第 1 轮") : (QString::fromUtf8("第 ") + QString::number(iterationHistory.size() + 1) + QString::fromUtf8(" 轮")));
    labelCdError->setText(QString::fromUtf8("--"));
    labelStatus->setText(QString::fromUtf8("已删除第 %1 轮及其之后的迭代数据，可从当前保留记录继续计算。").arg(row + 1));
    { QSignalBlocker blocker(spinFinalDelta); spinFinalDelta->setValue(signedDeltaTotal); }
    showFinalResult(false);
}

void MainWindow::onCalculateOffsetClicked()
{
    if (!converged)
    {
        QMessageBox::information(this, QString::fromUtf8("提示"), QString::fromUtf8("请先完成步骤1，使 CD 误差收敛。"));
        return;
    }
    showFinalResult();
}

void MainWindow::onExportClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, QString::fromUtf8("导出输入参数"), QString::fromUtf8("MirrorAdjust.json"), QString::fromUtf8("JSON 文件 (*.json)"));
    if (fileName.isEmpty()) return;
    if (!fileName.endsWith(QString::fromUtf8(".json"), Qt::CaseInsensitive)) fileName += QString::fromUtf8(".json");
    QJsonObject o;
    o["zA"]=spinZA->value(); o["zB"]=spinZB->value(); o["zC"]=spinZC->value(); o["zD"]=spinZD->value();
    o["diameterA"]=spinDiameterA->value(); o["diameterB"]=spinDiameterB->value(); o["diameterC"]=spinDiameterC->value(); o["diameterD"]=spinDiameterD->value();
    o["C0"]=spinC0->value(); o["A0"]=spinA0->value(); o["R"]=spinRadius->value(); o["H"]=spinH->value(); o["Y1"]=spinY1Input->value(); o["E"]=spinTrim->value(); o["cOffset"]=spinCOffset->value(); o["dOffset"]=spinDOffset->value();
    o["tolerance"]=spinTolerance->value(); o["finalDelta"]=spinFinalDelta->value(); o["theta"]=spinTheta->value();
    o["iterationCount"]=iterationCount; o["signedDeltaTotal"]=signedDeltaTotal; o["deltaTotal"]=deltaTotal; o["converged"]=converged;
    QJsonArray rounds;
    for(const IterationRecord &r : iterationHistory){ QJsonObject x; x["round"]=r.round; x["zA"]=r.zA; x["zB"]=r.zB; x["zC"]=r.zC; x["zD"]=r.zD; x["signedDelta"]=r.signedDelta; x["cumulativeDelta"]=r.cumulativeDelta; x["clockwise"]=r.clockwise; x["manual"]=r.manual; x["hasDelta"]=r.hasDelta; rounds.append(x); }
    o["iterations"]=rounds;
    QFile f(fileName); if(!f.open(QIODevice::WriteOnly)){ QMessageBox::warning(this,QString::fromUtf8("导出失败"),f.errorString()); return; }
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
}

void MainWindow::onImportClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, QString::fromUtf8("导入输入参数"), QString(), QString::fromUtf8("JSON 文件 (*.json)"));
    if (fileName.isEmpty()) return;
    QFile f(fileName); if(!f.open(QIODevice::ReadOnly)){ QMessageBox::warning(this,QString::fromUtf8("导入失败"),f.errorString()); return; }
    QJsonParseError pe; QJsonDocument doc=QJsonDocument::fromJson(f.readAll(),&pe);
    if(pe.error!=QJsonParseError::NoError || !doc.isObject()){ QMessageBox::warning(this,QString::fromUtf8("导入失败"),QString::fromUtf8("JSON 文件格式不正确。")); return; }
    QJsonObject o=doc.object();
    auto setD=[&](const char *k,QDoubleSpinBox *b){ if(o.contains(k)&&o.value(k).isDouble()) b->setValue(o.value(k).toDouble()); };
    setD("zA",spinZA);setD("zB",spinZB);setD("zC",spinZC);setD("zD",spinZD);
    setD("diameterA",spinDiameterA);setD("diameterB",spinDiameterB);setD("diameterC",spinDiameterC);setD("diameterD",spinDiameterD);
    setD("C0",spinC0);setD("A0",spinA0);setD("R",spinRadius);setD("H",spinH);setD("Y1",spinY1Input);setD("E",spinTrim);setD("cOffset",spinCOffset);setD("dOffset",spinDOffset);setD("tolerance",spinTolerance);
    // 导入值成为“重新开始”的新默认/基准值。
    firstZA=spinZA->value();firstZB=spinZB->value();firstZC=spinZC->value();firstZD=spinZD->value();
    firstDiameterA=spinDiameterA->value();firstDiameterB=spinDiameterB->value();firstDiameterC=spinDiameterC->value();firstDiameterD=spinDiameterD->value();
    firstC0=spinC0->value();firstA0=spinA0->value();firstR=spinRadius->value();firstH=spinH->value();firstY1Input=spinY1Input->value();firstE=spinTrim->value();firstCOffset=spinCOffset->value();firstDOffset=spinDOffset->value();firstTolerance=spinTolerance->value();firstRoundSnapshotValid=true;
    resetIterationState();
    if(o.contains("iterations") && o.value("iterations").isArray()) {
        QJsonArray rounds=o.value("iterations").toArray();
        for(const QJsonValue &v: rounds){ if(!v.isObject()) continue; QJsonObject x=v.toObject(); IterationRecord r; r.round=x.value("round").toInt(); r.zA=x.value("zA").toDouble(); r.zB=x.value("zB").toDouble(); r.zC=x.value("zC").toDouble(); r.zD=x.value("zD").toDouble(); r.signedDelta=x.value("signedDelta").toDouble(); r.cumulativeDelta=x.value("cumulativeDelta").toDouble(); r.clockwise=x.value("clockwise").toBool(); r.manual=x.value("manual").toBool(); r.hasDelta=x.contains("hasDelta") ? x.value("hasDelta").toBool() : true; appendHistoryRow(r); }
        iterationCount=iterationHistory.size(); signedDeltaTotal=o.contains("signedDeltaTotal") ? o.value("signedDeltaTotal").toDouble() : o.value("finalDelta").toDouble(); deltaTotal=o.value("deltaTotal").toDouble(); converged=o.value("converged").toBool(false);
        labelIteration->setText(converged ? QString::fromUtf8("已收敛") : (QString::fromUtf8("第 ")+QString::number(iterationCount+1)+QString::fromUtf8(" 轮")));
        btnMeasure->setText(QString::fromUtf8("计算本轮"));
        if(converged){ btnMeasure->setEnabled(false); btnManualDelta->setEnabled(false); diameterGroup->setEnabled(true); btnCalculateOffset->setEnabled(true); showStep1Result(); if(o.contains("finalDelta")&&o.value("finalDelta").isDouble()) spinFinalDelta->setValue(o.value("finalDelta").toDouble()); if(o.contains("theta")&&o.value("theta").isDouble()) spinTheta->setValue(o.value("theta").toDouble()); showFinalResult(); labelStatus->setText(QString::fromUtf8("已导入完整迭代记录，步骤1处于已收敛状态。")); }
        else { labelStatus->setText(QString::fromUtf8("已导入迭代记录，可从上一轮继续微调。")); }
    } else {
        labelStatus->setText(QString::fromUtf8("导入成功。导入值已作为新的默认基准值；“重新开始”将恢复到这组值。"));
    }
    updateCDirectionDisplay();
}
