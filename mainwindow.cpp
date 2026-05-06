#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QPainter>
#include <QMessageBox>
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 初始化定时器
    gameTimer = new QTimer(this);
    npcTimer = new QTimer(this);

    // 绑定信号与槽
    connect(ui->btnStart, &QPushButton::clicked, this, &MainWindow::onBtnStartClicked);
    connect(ui->btnPause, &QPushButton::clicked, this, &MainWindow::onBtnPauseClicked);
    connect(ui->btnExit, &QPushButton::clicked, this, &MainWindow::onBtnExitClicked);
    connect(gameTimer, &QTimer::timeout, this, &MainWindow::onGameTimerOut);
    connect(npcTimer, &QTimer::timeout, this, &MainWindow::onNpcTimerOut);

    // 初始状态
    currentState = STOPPED;
    
    // 版本 1 完成：初始化基础 UI 显示
    ui->label_sudu->setText("车速: 0 km/h");
    ui->label_licheng->setText("里程: 0 m | 时间: 0 s");
    ui->label_fenshuValue->setText("0");
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------- 游戏核心模块 ----------------

// 游戏初始化：所有变量的初始值都在这里设置
void MainWindow::initGame()
{
    playerX = 0.0;               // 在屏幕中间
    currentSudu = minSudu;       // 基础起步速度
    runDistance = 0.0;
    score = 0;
    timeElapsed = 0.0;
    lineOffset = 0.0;

    keyUpPressed = false;
    keyDownPressed = false;
    keyLeftPressed = false;
    keyRightPressed = false;

    npcList.clear();

    // 每 30ms 刷新一次画面 (约 33 帧)
    gameTimer->start(30); 
    // 根据常量设置NPC生成频率
    npcTimer->start(npcPinlv); 

    currentState = RUNNING;
    ui->btnStart->setEnabled(false);
}

// 游戏逻辑更新：赛车移动、NPC移动、参数更新
void MainWindow::updateGame()
{
    // 1. 处理玩家加速/减速 (松开按键后平滑过渡到 minSudu)
    if (keyUpPressed) {
        currentSudu += 2.0; // 加速快
        if (currentSudu > maxSudu) currentSudu = maxSudu;
    } else if (keyDownPressed) {
        currentSudu -= 3.0; // 刹车快
        if (currentSudu < 20) currentSudu = 20; // 最低保留20的速度
    } else {
        // 自然减速或恢复到基础速度（要求：2秒内平滑恢复）
        // 30ms 刷新一次，1秒约 33 次，2秒约 66 次
        if (currentSudu > minSudu) {
            currentSudu -= (maxSudu - minSudu) / 66.0; 
            if (currentSudu < minSudu) currentSudu = minSudu;
        } else if (currentSudu < minSudu) {
            currentSudu += (minSudu - 20) / 66.0;
            if (currentSudu > minSudu) currentSudu = minSudu;
        }
    }

    // 2. 处理玩家左右转向
    if (keyLeftPressed) {
        playerX -= 0.05;
        if (playerX < -1.2) playerX = -1.2; // 限制不出赛道边界
    }
    if (keyRightPressed) {
        playerX += 0.05;
        if (playerX > 1.2) playerX = 1.2;
    }

    // 3. 更新行驶数据
    double speedMetersPerSec = currentSudu * 1000.0 / 3600.0;
    double distThisFrame = speedMetersPerSec * (30.0 / 1000.0); // 30ms 走过的距离
    runDistance += distThisFrame;
    timeElapsed += 0.03;
    score = static_cast<int>(runDistance / 10.0); // 每 10 米 1 分

    // 虚线动画偏移量计算
    lineOffset += currentSudu * 0.1;
    if (lineOffset > 100) lineOffset = 0; // 重置偏移量制造循环滚动错觉

    // 4. 更新 NPC 位置
    for (int i = 0; i < npcList.size(); ++i) {
        // NPC 相对玩家向下移动，车速越快 NPC 下来得越快
        npcList[i].logicalY += currentSudu * 0.05; 
    }
    
    // 清除超出屏幕边界（下方）的 NPC
    for (int i = npcList.size() - 1; i >= 0; --i) {
        if (npcList[i].logicalY > 800) {
            npcList.removeAt(i);
        }
    }

    // 5. 碰撞检测
    checkCollision();

    // 更新 UI 文字
    ui->label_sudu->setText(QString("车速: %1 km/h").arg(static_cast<int>(currentSudu)));
    ui->label_licheng->setText(QString("里程: %1 m | 时间: %2 s").arg(static_cast<int>(runDistance)).arg(timeElapsed, 0, 'f', 1));
    ui->label_fenshuValue->setText(QString::number(score));

    // 调用 paintEvent 重新绘图
    update();
}

// 核心绘图逻辑：由 paintEvent 调用
void MainWindow::paintGame(QPainter &painter)
{
    // ================= 伪3D 透视绘图核心 =================
    // 1. 画背景 (上半部分天空，下半部分草地)
    painter.fillRect(0, 0, 800, horizonY, QColor(135, 206, 235)); // 天空蓝
    painter.fillRect(0, horizonY, 800, 600 - horizonY, QColor(34, 139, 34)); // 森林绿 (草地)

    // 2. 画赛道 (透视梯形：远窄近宽)
    int roadTopWidth = 100;
    int roadBottomWidth = guidaoKuandu;
    QPolygon roadPoly;
    roadPoly << QPoint(400 - roadTopWidth/2, horizonY)
             << QPoint(400 + roadTopWidth/2, horizonY)
             << QPoint(400 + roadBottomWidth/2, 600)
             << QPoint(400 - roadBottomWidth/2, 600);
    painter.setBrush(QColor(100, 100, 100)); // 柏油路灰
    painter.setPen(Qt::NoPen);
    painter.drawPolygon(roadPoly);

    // 3. 画车道虚线
    QPen linePen(Qt::white, 3, Qt::SolidLine);
    painter.setPen(linePen);
    for (int i = 0; i < 20; ++i) { // 将赛道分段画虚线
        double progress1 = (i * 20.0 + lineOffset) / 400.0;
        double progress2 = (i * 20.0 + lineOffset + 10.0) / 400.0;
        
        if (progress1 > 1.0) continue;
        if (progress2 > 1.0) progress2 = 1.0;

        int y1 = horizonY + progress1 * (600 - horizonY);
        int w1 = roadTopWidth + progress1 * (roadBottomWidth - roadTopWidth);
        int y2 = horizonY + progress2 * (600 - horizonY);
        int w2 = roadTopWidth + progress2 * (roadBottomWidth - roadTopWidth);

        // 左车道线
        painter.drawLine(400 - w1/6, y1, 400 - w2/6, y2);
        // 右车道线
        painter.drawLine(400 + w1/6, y1, 400 + w2/6, y2);
    }

    // 4. 辅助函数：根据逻辑坐标获取屏幕真实 Rect (体现近大远小)
    auto getScreenRect = [&](double logX, double logY, bool isPlayer) -> QRectF {
        double progress = logY / (600.0 - horizonY); 
        if (progress < 0) progress = 0;
        if (progress > 1) progress = 1;

        double screenY = horizonY + progress * (600 - horizonY);
        double currentRoadWidth = roadTopWidth + progress * (roadBottomWidth - roadTopWidth);
        
        double screenX = 400 + logX * (currentRoadWidth / 2.0 * 0.8);

        double carWidth = 20 + 60 * progress;
        double carHeight = 10 + 40 * progress; 

        if (isPlayer) {
            return QRectF(400 + playerX * (roadBottomWidth / 2.0 * 0.8) - 40, 500, 80, 50);
        }
        return QRectF(screenX - carWidth/2, screenY - carHeight/2, carWidth, carHeight);
    };

    // 5. 绘制 NPC
    painter.setBrush(QColor(200, 50, 50)); // 红色 NPC
    for (const auto &npc : npcList) {
        QRectF npcRect = getScreenRect(npc.logicalX, npc.logicalY, false);
        // 版本 1 完成：用矩形画 NPC。版本 2 待加：将 drawRect 替换为图片
        painter.drawRect(npcRect);
    }

    // 6. 绘制玩家赛车
    QRectF playerRect = getScreenRect(playerX, 0, true);
    painter.setBrush(QColor(50, 50, 200)); // 蓝色玩家赛车
    // 版本 1 完成：用矩形画赛车。版本 2 待加：将 drawRect 替换为玩家小车图片
    painter.drawRect(playerRect);
}

// 生成NPC车辆
void MainWindow::createNpc()
{
    NpcCar newNpc;
    int laneRandom = QRandomGenerator::global()->bounded(3);
    if (laneRandom == 0) newNpc.logicalX = -1.0;
    else if (laneRandom == 1) newNpc.logicalX = 0.0;
    else newNpc.logicalX = 1.0;

    newNpc.logicalY = 0;
    newNpc.type = 0;

    npcList.append(newNpc);
}

// 碰撞检测
void MainWindow::checkCollision()
{
    double currentRoadWidth = guidaoKuandu;
    QRectF playerRect(400 + playerX * (currentRoadWidth / 2.0 * 0.8) - 40, 500, 80, 50);

    for (const auto &npc : npcList) {
        double progress = npc.logicalY / (600.0 - horizonY); 
        if (progress > 1) progress = 1;
        double screenY = horizonY + progress * (600 - horizonY);
        double roadW = 100 + progress * (guidaoKuandu - 100);
        double screenX = 400 + npc.logicalX * (roadW / 2.0 * 0.8);
        double carWidth = 20 + 60 * progress;
        double carHeight = 10 + 40 * progress; 
        
        QRectF npcRect(screenX - carWidth/2, screenY - carHeight/2, carWidth, carHeight);

        // 预留：版本 2 可以将 QRectF::intersects 改写成带像素透明度的完美碰撞检测
        if (playerRect.intersects(npcRect)) {
            currentState = GAMEOVER;
            gameTimer->stop();
            npcTimer->stop();
            QMessageBox::information(this, "游戏结束", QString("发生碰撞！\n最终得分：%1").arg(score));
            ui->btnStart->setEnabled(true);
            ui->btnStart->setText("重新开始");
            break;
        }
    }
}

// ================= 预留扩展函数区域 =================
void MainWindow::danjiaSudu() {
    // 预留给版本2：当按下特殊按键时调用此函数，速度突破 maxSudu
}

void MainWindow::chuliDaoju() {
    // 预留给版本3：在这里遍历地上的道具，如果玩家吃到，就加分或者无敌
}
// ===================================================

// ---------------- 定时器与事件处理 ----------------

void MainWindow::onGameTimerOut()
{
    if (currentState == RUNNING) {
        updateGame();
    }
}

void MainWindow::onNpcTimerOut()
{
    if (currentState == RUNNING) {
        createNpc();
    }
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    paintGame(painter);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (currentState != RUNNING) return;

    switch (event->key()) {
        case Qt::Key_Up:    keyUpPressed = true; break;
        case Qt::Key_Down:  keyDownPressed = true; break;
        case Qt::Key_Left:  keyLeftPressed = true; break;
        case Qt::Key_Right: keyRightPressed = true; break;
        case Qt::Key_P:     onBtnPauseClicked(); break;
    }
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    switch (event->key()) {
        case Qt::Key_Up:    keyUpPressed = false; break;
        case Qt::Key_Down:  keyDownPressed = false; break;
        case Qt::Key_Left:  keyLeftPressed = false; break;
        case Qt::Key_Right: keyRightPressed = false; break;
    }
}

// ---------------- 按钮槽函数 ----------------

void MainWindow::onBtnStartClicked()
{
    this->setFocus(); 
    initGame();
}

void MainWindow::onBtnPauseClicked()
{
    this->setFocus(); 
    if (currentState == RUNNING) {
        currentState = PAUSED;
        gameTimer->stop();
        npcTimer->stop();
        ui->btnPause->setText("继续");
    } else if (currentState == PAUSED) {
        currentState = RUNNING;
        gameTimer->start(30);
        npcTimer->start(npcPinlv);
        ui->btnPause->setText("暂停");
    }
}

void MainWindow::onBtnExitClicked()
{
    this->close();
}