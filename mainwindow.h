#ifndef MAINWINDOW_H
#define MAINWINDOW_H
//mainwindow头文件定义
#include <QMainWindow>
//#include "mygraphicsview.h"
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QGraphicsEllipseItem>
#include <QStringListModel>
#include <QStandardItemModel>
#include <QModelIndex>
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE
//鼠标移动
class QMouseEvent;
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    //构造析构函数
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    //最近100个点
    void setnearpoint(double x,double y);
    //最短路
    void setshortestpath(int x,int y,int time);
    //刷新路径
    void updatepath();
    //刷新点+点抽稀
    void updatepoint();
    //边抽稀且保持连通
    void updateedge();
    //让选择的点移到视图中心，并将图放大最大以显示全部边
    void pointToCenter(double x,double y);
    //让路径移到视图中心，自适应放大路径
    void showPathCenter();
    //更新地图可视点（地图缩放功能）
    void updateVisiblePoints();

    /*double NowAmplification=1;
    double NowLeft=0,NowTop=0;
    bool m_bDrag;
    QPoint mouseStartPoint;
    QPoint windowTopLeftPoint;
    */
    //场景
    QGraphicsScene *m_scene;
protected:
    //右键双击槽函数
    void mouseDoubleClickEvent(QMouseEvent *event);
private slots:
    //最近100个点按钮
    void on_nearpt_clicked();
    //最短路按钮

    //时间最短路按钮

    //重置，返回完整视图按钮



    void on_pushButton_clicked();

    void on_pushButton_2_clicked();

    void on_pushButton_3_clicked();

private:
    //ui界面
    Ui::MainWindow *ui;
    double m_fullViewScale; //保存完整视图的缩放级别
    bool m_isFirstPathShow; //是否是第一次显示路径

};
#endif // MAINWINDOW_H
