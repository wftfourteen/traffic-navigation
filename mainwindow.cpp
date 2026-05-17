#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QPainter>
#include <bits/stdc++.h>
#include <QMouseEvent>
#include <QMessageBox>
//#include <QDebug>
#include <QColor>
#include "Graph.h"
#include "mythread.h"
#include"mygraphicsview.h"
MyThread mythread;//线程
const int pointnum=10000;//点数
bool vispath1[50005];//最短路占用边标记
bool vispath2[50005];//最近点占用边标记
bool vispoint1[10005];//最短路占用点标记
bool vispoint2[10005];//最近点占用点标记
QGraphicsLineItem *litem[50005];//边图元
QGraphicsEllipseItem *ellipseitem[50005];//点图元
Graph Gp(pointnum);//构造图
MyGraphicsView *graphicsView;//视图指针
std::vector<int> shortestpath;//最短路存储
std::vector<int> nearpoint;//最近点存储

//主窗口构造函数
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow),
    m_fullViewScale(1.0), m_isFirstPathShow(true)
{
    ui->setupUi(this);//ui绑定
    this->setFixedSize(1002,909);
    m_scene=new QGraphicsScene;//场景创建
    graphicsView=new MyGraphicsView(this);//视图创建绑定主窗口
    graphicsView->resize(680,557);//视图大小设定
      graphicsView->move(5, 110);
    graphicsView->setScene(m_scene);//场景塞进视图
    graphicsView->setSceneRect(0,0,680,680);//场景大小设定，场景的逻辑坐标系范围是 0 到 680

    connect(graphicsView, &MyGraphicsView::scalingChanged, this, &MainWindow::updateVisiblePoints);

    // 添加"重置"快捷键
    // *shortcut = new QShortcut(QKeySequence("Ctrl+H"), this);
    //connect(shortcut, &QShortcut::activated,
            //this, &MainWindow::on_clear_clicked);

    srand(time(0));
    Gp.StartRandFlow();//随机边流量线程启动
    auto edgenum=Gp.GetEdgeNums();//获取边数
    //初始化边图元并塞入场景
    for(int i=0;i<(int)edgenum;i++)
    {
        litem[i]=new QGraphicsLineItem;
        QGraphicsLineItem *item=litem[i];
        item->setPos(0,0); // 可以省略，默认局部原点坐标（0，0）
        //除50适应实际大小
        // 32700/680约等于50
        item->setLine(Gp.P[Gp.E[i].P1].x/50,Gp.P[Gp.E[i].P1].y/50,Gp.P[Gp.E[i].P2].x/50,Gp.P[Gp.E[i].P2].y/50);
        m_scene->addItem(item);//加入边图元
    }
    //刷新边流量
    updatepath();
    //初始化点塞入场景
    for(int i=1;i<=pointnum;i++)
    {
        ellipseitem[i]=new QGraphicsEllipseItem;
        QGraphicsEllipseItem *item=ellipseitem[i];
        item->setPos(0,0);
        item->setPen(QPen(Qt::black)); //设置边框为黑色
        item->setBrush(Qt::black); // 设置圆填充颜色为黑色
        item->setRect(QRect(Gp.P[i].x/50,Gp.P[i].y/50,1,1)); // 左上角局部坐标，宽，高
        m_scene->addItem(item);
    }
    //一启动就按当前缩放等级来抽稀
    updatepoint();
    updateedge();

    mythread.setMainWindow(this);//先把this指针传进去
    mythread.start();//再线程启动
}
//获取最近100个点
void MainWindow::setnearpoint(double x,double y)
{
    if (x < 0 || x > 32767 || y < 0 || y > 32767) {
        QMessageBox::warning(this, "错误", "坐标不在范围 (0-32767)内");
        return;
    }
    //将之前存储的置零
    for(int i=1;i<(int)nearpoint.size();i++)
    {
        for(auto [_,eg]:Gp.G[nearpoint[i]])
        {
            int num=eg,num2=eg^1;
            vispath2[num]=vispath2[num2]=0;
        }
        vispoint2[nearpoint[i]]=0;
    }
    //刷新一下刷掉之前的
    updatepath();
    updatepoint();
    Point tmp;
    tmp.x=x,tmp.y=y;
    //调用最近点函数
    nearpoint=(Gp.GetClosestPoints(tmp));
    //染色
    for(int i=1;i<(int)nearpoint.size();i++)
    {
        for(auto [_,eg]:Gp.G[nearpoint[i]])
        {
            int num=eg,num2=eg^1;//
            vispath2[num]=vispath2[num2]=1;
            litem[num]->setPen(QPen(QColor("#4169e1"),2));
            litem[num2]->setPen(QPen(QColor("#4169e1"),2));
        }
        vispoint2[nearpoint[i]]=1;
        QGraphicsEllipseItem *item=ellipseitem[nearpoint[i]];
        item->setPen(QPen(Qt::blue));
        item->setBrush(Qt::blue);
    }
    //获取点编号并展示在列表里
    QStandardItemModel *ItemModel =new QStandardItemModel(this);
    for(int i=1;i<(int)nearpoint.size();i++)
    {
        QString string=QString::number(nearpoint[i]); // 转换为string
        QStandardItem *item=new QStandardItem(string);
        ItemModel->appendRow(item);
    }
    ui->listView->setModel(ItemModel);
    return;
}
//最短路函数
void MainWindow::setshortestpath(int x,int y,int time)
{
    if (x < 1 || x > 10000 || y < 1 || y > 10000) {
        QMessageBox::warning(this, "错误", "点编号不在范围 (1-10000)内");
        return;}
    //将之前最短路置零
    for(int i=0;i<(int)shortestpath.size();i++)
    {
        int &num=shortestpath[i];
        int num2=num^1;
        int p1num=Gp.E[num].P1,p2num=Gp.E[num].P2;
        vispath1[num]=vispath1[num2]=0;
        vispoint1[p1num]=vispoint1[p2num]=0;
    }
    //刷掉
    updatepath();
    updatepoint();
    double totdistance,tottime;//记录距离和时间
    shortestpath=Gp.astar(x,y,&Gp,time,totdistance,tottime);//调用最短路函数
    //最短路染色
    for(int i=0;i<(int)shortestpath.size();i++)
    {
        int &num=shortestpath[i];
        int num2=num^1;
        int p1num=Gp.E[num].P1,p2num=Gp.E[num].P2;
        vispath1[num]=vispath1[num2]=1;
        vispoint1[p1num]=vispoint1[p2num]=1;
        litem[num]->setPen(QPen(QColor("#006400"),2));
        litem[num2]->setPen(QPen(QColor("#006400"),2));
        ellipseitem[p1num]->setPen(QPen(Qt::blue,2));
        ellipseitem[p1num]->setBrush(Qt::blue);
        ellipseitem[p2num]->setBrush(Qt::blue);
        ellipseitem[p2num]->setPen(QPen(Qt::blue,2));
    }
    //展示时间和距离
    QString tme="时间：";
    tme+=QString::number(tottime,'f',2);
    tme+="s";
    ui->label_3->setText(tme);
    QString dis="距离：";
    dis+=QString::number(totdistance,'f',2);
    dis+="m";
    ui->label_4->setText(dis);
}
//刷新边
void MainWindow::updatepath()
{
    auto edgenum=Gp.GetEdgeNums();
    //对所有边遍历
    //是否每次都需要刷新所有的边？
    for(int i=0;i<(int)edgenum;i++)
    {
        QGraphicsLineItem *item=litem[i];
        // 最短路边染色
        if(vispath1[i])
        {
            item->setPen(QPen(QColor("#006400"),2)); // 加宽以示区别
            continue; // 跳过以下操作，进入下一个循环
        }
        // 最近路边染色
        else if(vispath2[i])
        {
            item->setPen(QPen(QColor("#4169e1"),2));
            continue;
        }
        //根据流量比例染色
        double fdc=1.0*Gp.E[i].flow/Gp.E[i].capacity;
        if(fdc<=0.5)item->setPen(QColor("#3CB371"));
        else if(fdc<=0.8)item->setPen(QColor("#ffff00"));
        else if(fdc<=1.0)item->setPen(QColor("#A52A2A"));
        else if(fdc<=1.5)item->setPen(QColor("#8B0000"));
        else item->setPen(QColor("#800000"));
    }
}
//刷新点+点抽稀
void MainWindow::updatepoint()
{
    //获取当前缩放级别
    int scaleOffset = graphicsView->get_m_scalingOffset();

    //缩放到最大情况下，显示全部点
    if (scaleOffset >= 5)
    {
        for (int i = 1; i <= pointnum; i++)
        {
            ellipseitem[i]->setVisible(true);
            if (vispoint1[i] || vispoint2[i]) {
                continue;
            }
            else{
                QGraphicsEllipseItem *item = ellipseitem[i];
                item->setPen(QPen(Qt::black));
                item->setBrush(Qt::black);
            }
        }
        return;
    }

    //普通情况下，根据缩放级别设定抽稀步长（放大缩小的时候动态变化）
    int gridSize = 1;
    if (scaleOffset <= 2) gridSize = 10;
    else if (scaleOffset == 3) gridSize = 6;
    else if (scaleOffset == 4) gridSize = 3;
    else gridSize = 1; // 放得很大了，尽量多显示细节

    //用哈希表记录每个小格子是否已有代表点
    QSet<QPair<int, int>> occupiedGrids;

    for (int i = 1; i <= pointnum; i++)
    {
        QGraphicsEllipseItem *item = ellipseitem[i];

        //先检查是不是高亮的（最短路径点 or 最近点）
        if (vispoint1[i] || vispoint2[i]) {
            item->setVisible(true); // 高亮点必须显示
            continue;
        }

        //计算这个点所在的格子编号
        int grid_x = static_cast<int>(Gp.P[i].x / 50) / gridSize;
        int grid_y = static_cast<int>(Gp.P[i].y / 50) / gridSize;
        QPair<int, int> grid(grid_x, grid_y);

        //如果这个格子还没有点，就显示这个点，并标记
        if (!occupiedGrids.contains(grid)) {
            occupiedGrids.insert(grid);
            item->setVisible(true);
            item->setPen(QPen(Qt::black));
            item->setBrush(Qt::black);
        }
        else {
            //这个格子已经有点了，隐藏这个点
            item->setVisible(false);
        }
    }
}

//边抽稀且保持连通
void MainWindow::updateedge()
{
    auto edgenum = Gp.GetEdgeNums();
    int scaleOffset = graphicsView->get_m_scalingOffset();

    //缩放到最大情况下，显示全部边
    if (scaleOffset >= 5)
    {
        auto edgenum = Gp.GetEdgeNums();
        for (int i = 0; i < (int)edgenum; i++) {
            litem[i]->setVisible(true);
        }
        return;
    }

    //普通情况：按可见点连通子图补边
    int gridSize = 1;
    if (scaleOffset <= 2) gridSize = 10;
    else if (scaleOffset == 3) gridSize = 6;
    else if (scaleOffset == 4) gridSize = 3;
    else gridSize = 1;

    // 第一步：确定可见的点
    QSet<int> visiblePoints;
    QMap<QPair<int,int>, int> pointGrid;

    for (int i = 1; i <= pointnum; i++)
    {
        if (vispoint1[i] || vispoint2[i]) {
            visiblePoints.insert(i);
            continue;
        }

        int grid_x = static_cast<int>(Gp.P[i].x / 50) / gridSize;
        int grid_y = static_cast<int>(Gp.P[i].y / 50) / gridSize;
        QPair<int, int> grid(grid_x, grid_y);

        if (!pointGrid.contains(grid)) {
            pointGrid[grid] = i;
            visiblePoints.insert(i);
        }
    }

    // 第二步：并查集初始化
    QMap<int, int> fa;
    for (int v : visiblePoints) fa[v] = v;

    auto find = [&](int x) {
        while (fa[x] != x) x = fa[x] = fa[fa[x]];
        return x;
    };
    auto unite = [&](int x, int y) {
        x = find(x); y = find(y);
        if (x != y) fa[x] = y;
    };

    // 第三步：先全部隐藏所有边
    for (int i = 0; i < (int)edgenum; i++) {
        litem[i]->setVisible(false);
    }

    // 第四步：使用KD树构建代表点近邻边
    std::vector<Point> repPoints;
    std::vector<int> repIds;
    for (int id : visiblePoints) {
        repPoints.push_back(Gp.P[id]);
        repIds.push_back(id);
    }

    // 构造KD树并提取近邻边
    KDTree kdt(repPoints);
    auto knnEdges = kdt.getKNNGraphEdges(5, repPoints); // 5为近邻数

    // 映射到原图编号，并构建Kruskal边集
    struct EdgeData { int u, v; double dis; };
    std::vector<EdgeData> edges;
    for (auto& [i, j, d] : knnEdges) {
        int u = repIds[i];
        int v = repIds[j];
        edges.push_back({u, v, d});
    }

    // 排序 + 并查集构建MST
    std::sort(edges.begin(), edges.end(), [](const EdgeData& a, const EdgeData& b) {
        return a.dis < b.dis;
    });
    for (auto& e : edges) {
        if (find(e.u) != find(e.v)) {
            unite(e.u, e.v);
            // 查找原始边编号（保留显示原有边）
            for (unsigned int i = 0; i < edgenum; i++) {
                int uu = Gp.E[i].P1, vv = Gp.E[i].P2;
                if ((uu == e.u && vv == e.v) || (uu == e.v && vv == e.u)) {
                    litem[i]->setVisible(true);
                    break;
                }
            }
        }
    }

    // 第五步：再补充局部短边
    double distanceThreshold = 500.0 / gridSize; // 距离阈值，根据缩放等级动态变化

    for (int i = 0; i < (int)edgenum; i++)
    {
        int u = Gp.E[i].P1, v = Gp.E[i].P2;
        if (visiblePoints.contains(u) && visiblePoints.contains(v)) {
            double dis = distance(Gp.P[u], Gp.P[v]);
            if (dis <= distanceThreshold) {
                litem[i]->setVisible(true);
            }
        }
    }

    // 第六步：高亮边必须强制显示
    for (int i = 0; i < (int)edgenum; i++) {
        if (vispath1[i] || vispath2[i]) {
            litem[i]->setVisible(true);
        }
    }
}

//让选择的点移到视图中心，并将图放到最大以显示全部边
void MainWindow::pointToCenter(double x,double y){
    int temp=graphicsView->get_m_scalingOffset();
    //判断是否放到最大
    while(temp++<5){
        graphicsView->scaling(1.6); //放大1.6倍
    }
    graphicsView->set_m_scalingOffset(5);
    graphicsView->centerOn(QPointF(x, y));
}

//让路径移到视图中心，自适应放大路径
void MainWindow::showPathCenter()
{
    if (shortestpath.empty())
    {
        return;
    }

    //如果是第一次显示路径，保存完整视图的缩放级别
    if (m_isFirstPathShow)
    {
        m_fullViewScale = graphicsView->transform().m11();
        m_isFirstPathShow = false;
        graphicsView->wheelLimit=false;
    }

    //计算路径的边界矩形（使用场景坐标）
    double minX = 680, maxX = 0, minY = 680, maxY = 0;
    for (int i = 0; i < (int)shortestpath.size(); i++) {
        int &num = shortestpath[i];
        //直接使用场景坐标（已除以50的坐标）
        double x1 = Gp.P[Gp.E[num].P1].x/50.0;
        double y1 = Gp.P[Gp.E[num].P1].y/50.0;
        double x2 = Gp.P[Gp.E[num].P2].x/50.0;
        double y2 = Gp.P[Gp.E[num].P2].y/50.0;

        minX = qMin(minX, qMin(x1, x2));
        maxX = qMax(maxX, qMax(x1, x2));
        minY = qMin(minY, qMin(y1, y2));
        maxY = qMax(maxY, qMax(y1, y2));
    }

    //计算中心点和路径尺寸
    QPointF center((minX + maxX) / 2, (minY + maxY) / 2);
    double pathWidth = maxX - minX;
    double pathHeight = maxY - minY;

    //获取当前视图尺寸
    QSize viewSize = graphicsView->viewport()->size();
    double viewWidth = viewSize.width();
    double viewHeight = viewSize.height();

    //计算适合路径的缩放比例（留15%边距）
    double scaleX = viewWidth / (pathWidth * 1.15);
    double scaleY = viewHeight / (pathHeight * 1.15);
    double pathScale = qMin(scaleX, scaleY);

    //限制最小缩放（不能太小以至于看不清）
    pathScale = qMax(pathScale, 0.5);

    //获取当前缩放级别
    double currentScale = graphicsView->transform().m11();

    //如果当前已经放大到比路径缩放级别更大，则保持当前缩放
    //否则缩放到适合路径的级别
    if (currentScale < pathScale) {
        double scaleFactor = pathScale / currentScale;
        graphicsView->scale(scaleFactor, scaleFactor);
    }

    //居中显示路径
    graphicsView->centerOn(center);

    updatepoint();
    updatepath();
    updateedge();
}

void MainWindow::updateVisiblePoints()
{
    updatepoint();   // 刷新点（按缩放等级抽稀）
    updateedge();    // 刷新边（根据当前可见点保持连通）

    /*int scaling = graphicsView->get_m_scalingOffset(); // 当前缩放等级
    const int gridSize = 34; // 每格大小（680/20格 ≈ 34像素一格）

    if (scaling <= 2) { // 缩小状态，稀疏显示
        // 创建一个网格，比如20×20
        const int numGrid = 20;
        bool gridOccupied[20][20] = {}; // 标记每个格子是否已经有点了

        for (int i = 1; i <= pointnum; ++i) {
            double x = Gp.P[i].x / 50.0;
            double y = Gp.P[i].y / 50.0;
            int gridX = static_cast<int>(x / gridSize);
            int gridY = static_cast<int>(y / gridSize);

            if (gridX >= 0 && gridX < numGrid && gridY >= 0 && gridY < numGrid) {
                if (!gridOccupied[gridX][gridY]) {
                    ellipseitem[i]->setVisible(true); // 选中第一个点显示
                    gridOccupied[gridX][gridY] = true;
                } else {
                    ellipseitem[i]->setVisible(false); // 同格子其他点隐藏
                }
            } else {
                ellipseitem[i]->setVisible(false); // 超出范围隐藏
            }
        }
    } else { // 放大状态，全显示
        for (int i = 1; i <= pointnum; ++i) {
            ellipseitem[i]->setVisible(true);
        }
    }*/
}

//析构ui界面
MainWindow::~MainWindow()
{
    delete ui;
}

//最近100个点按钮
void MainWindow::on_nearpt_clicked()
{
    double x=ui->inputx->text().toDouble();
    double y=ui->inputy->text().toDouble();
    if (x < 0 || x > 32767 || y < 0 || y > 32767) {
        QMessageBox::warning(this, "错误", "坐标不在范围 (0-32767)内");
        return;
    }
    pointToCenter(x/50,y/50);
    MainWindow::setnearpoint(x,y);

    updatepoint();
    updateedge();
}


//右键双击函数
void MainWindow::mouseDoubleClickEvent(QMouseEvent *event)
{
    if(event->button()!=Qt::RightButton)return;
    QPointF nowAnchor=graphicsView->mapToScene(event->pos());//获取的是视图的坐标要下沉到场景去获取真实坐标
    double x=nowAnchor.x()*50,y=nowAnchor.y()*50; // 转换成实际坐标
    if (x < 0 || x > 32767 || y < 0 || y > 32767) {
        QMessageBox::warning(this, "错误", "坐标不在范围 (0-32767)内");
        return;
    }
    else
    {
        ui->inputx->setText(QString::number(x)); // 坐标显示
        ui->inputy->setText(QString::number(y));
        pointToCenter(x/50,y/50);
        setnearpoint(x,y);
    }

    updatepoint();
    updateedge();
}
//刷新边函数同上（由于线程隔开类的调用）
void MyThread::wode()
{
    if (mw_ptr == nullptr) return; // 保险判断

    mw_ptr->updatepoint();  // 先按当前缩放比例，抽稀点
    mw_ptr->updateedge();   // 再按代表点连通性，抽稀边

    auto edgenum=Gp.GetEdgeNums();
    for(int i=0;i<(int)edgenum;i++)
    {
        if (!litem[i]->isVisible()) continue; // 如果边不可见，跳过，不用上色
        QGraphicsLineItem *item=litem[i];
        if(vispath1[i])
        {
            item->setPen(QPen(QColor("#006400"),2));
            continue;
        }
        else if(vispath2[i])
        {
            item->setPen(QPen(QColor("#4169e1"),2));
            continue;
        }
        double fdc=1.0*Gp.E[i].flow/Gp.E[i].capacity;
        if(fdc<=0.5)item->setPen(QColor("#3CB371"));
        else if(fdc<=0.8)item->setPen(QColor("#ffff00"));
        else if(fdc<=1.0)item->setPen(QColor("#A52A2A"));
        else if(fdc<=1.5)item->setPen(QColor("#8B0000"));
        else item->setPen(QColor("#800000"));
    }
}
//重置，返回完整视图按钮
void MainWindow::on_pushButton_clicked()
{
    //重置缩放
    graphicsView->resetTransform();
    graphicsView->scale(m_fullViewScale, m_fullViewScale);

    //居中显示整个图
    graphicsView->centerOn(QPointF(340, 340)); // 场景中心点(680/2)
    //graphicsView->set_m_scalingOffset(1);

    //重置路径显示状态
    m_isFirstPathShow = true;
    graphicsView->wheelLimit=true;

    //清除当前路径显示
    shortestpath.clear();
    updatepath();
    updatepoint();
}

//最短路按钮
void MainWindow::on_pushButton_2_clicked()
{
    int x=ui->inputx_2->text().toInt();
    int y=ui->inputy_2->text().toInt();
    if (x < 1 || x > 10000 || y < 1 || y > 10000) {
        QMessageBox::warning(this, "错误", "点编号不在范围 (1-10000)内");
        return;
    }
    MainWindow::setshortestpath(x,y,0);
    showPathCenter();

    updatepoint();
    updateedge();
}

//时间最短路按钮
void MainWindow::on_pushButton_3_clicked()
{
    int x=ui->inputx_2->text().toInt();
    int y=ui->inputy_2->text().toInt();
    if (x < 1 || x > 10000 || y < 1 || y > 10000) {
        QMessageBox::warning(this, "错误", "点编号不在范围 (1-10000)内");
        return;
    }
    MainWindow::setshortestpath(x,y,1);
    showPathCenter();

    updatepoint();
    updateedge();
}

