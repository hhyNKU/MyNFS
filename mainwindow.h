// MyNFS 赛车游戏 版本1.0
// 已实现功能：基本移动、碰撞检测、计分、伪3D透视绘制
// 待实现功能（版本2）：氮气加速、生命值系统
// 待实现功能（版本3）：背景音乐、道具系统

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QKeyEvent>
#include <QList>
#include <QRectF>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

// ================= 核心参数集中管理 =================
const int maxSudu = 180;        // 赛车最大速度 (km/h)
const int minSudu = 60;         // 赛车最小基础速度 (km/h)
const int npcPinlv = 2000;      // NPC生成间隔（毫秒）
const int guidaoKuandu = 600;   // 赛道在屏幕底部的宽度
const int horizonY = 200;       // 地平线的 Y 坐标（伪 3D 消失点）
// ===================================================

// NPC 车辆结构体
struct NpcCar {
    double logicalX; // 逻辑横坐标：-1 (左车道), 0 (中车道), 1 (右车道)
    double logicalY; // 逻辑纵坐标：从地平线(0) 向下移动到屏幕底部
    int type;        // 预留字段：车辆类型（以后可以用来区分不同外观）
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    // Qt 事件重写
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private slots:
    // UI 按钮槽函数
    void onBtnStartClicked();
    void onBtnPauseClicked();
    void onBtnExitClicked();

    // 定时器主循环
    void onGameTimerOut();
    void onNpcTimerOut();

private:
    Ui::MainWindow *ui;

    // 定时器
    QTimer *gameTimer; // 游戏主刷新定时器 (控制帧率)
    QTimer *npcTimer;  // NPC 生成定时器

    // 游戏状态枚举
    enum GameState { STOPPED, RUNNING, PAUSED, GAMEOVER };
    GameState currentState;

    // 玩家赛车数据
    double playerX;     // 玩家横向逻辑坐标 (-1 到 1)
    double currentSudu; // 当前车速
    bool keyUpPressed;  // 键盘状态标识
    bool keyDownPressed;
    bool keyLeftPressed;
    bool keyRightPressed;

    // 游戏数据
    double runDistance; // 行驶里程 (米)
    int score;          // 分数
    double timeElapsed; // 游戏经过的时间 (秒)
    double lineOffset;  // 用于绘制车道虚线滚动的偏移量

    QList<NpcCar> npcList; // 当前屏幕上的 NPC 列表

    // ================= 核心模块化独立函数 =================
    void initGame();          // 游戏初始化
    void updateGame();        // 游戏逻辑更新
    void paintGame(QPainter &painter); // 核心绘图逻辑
    void createNpc();         // 生成NPC
    void checkCollision();    // 碰撞检测

    // ================= 预留扩展函数 (空函数) =================
    // 版本2要加的：氮气加速功能
    void danjiaSudu();
    
    // 版本3要加的：道具系统
    void chuliDaoju();
};

#endif // MAINWINDOW_H