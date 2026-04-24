#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    //创建套接字
    socket = new QTcpSocket(this);
    //连接成功，发出connected信号
    connect(socket,&QTcpSocket::connected,this,
            [this](){
        ui->label_state->setText("state:connecting...");
        ui->label_state->setStyleSheet("color: green;");
    });
    //如果服务器给客户端发送了消息，那么接收到消息时，套接字发出readyRead信号
    connect(socket,&QTcpSocket::disconnected,this,
            [this](){
        ui->label_state->setText("state:disconnect");
        ui->label_state->setStyleSheet("color: red;");
    });

    connect(socket,&QTcpSocket::readyRead,this,&MainWindow::slots_readyRead);

    initChart();

    initTableWidget();


//    QString time = "time";
//    QString tem = "temp(°c)";
//    QString press = "press(MPa)";
//    QString round = "round(rpm)";

//    int count = ui->tableWidget->rowCount();
//    qDebug()<<"count:"<<count;
//    ui->tableWidget->insertRow(count);

//    ui->tableWidget->setItem(count,0,new QTableWidgetItem(time));
//    ui->tableWidget->setItem(count,1,new QTableWidgetItem(tem));
//    ui->tableWidget->setItem(count,2,new QTableWidgetItem(press));
//    ui->tableWidget->setItem(count,3,new QTableWidgetItem(round));
}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::on_pushButton_clicked()
{
    QString ip = ui->lineEdit->text();
        quint16 port = ui->lineEdit_2->text().toShort();
        socket->connectToHost(ip, port);
}

void MainWindow::slots_readyRead()
{
    //校验是否存在可接收的一条消息（以\n为结尾）
    while(socket->canReadLine()){
        //1.读取消息（json格式字符串） trimmed()用于去掉 \r \n \t等
        QByteArray arr = socket->readLine().trimmed();

        QJsonDocument doc;
        doc = doc.fromJson(arr);
        QJsonObject data = doc.object();
        //2.界面显示出json字符串
        QString jsonstr(arr);
        ui->textBrowser->append(jsonstr);
        //3.解析json字符串
        double tem = data["temperature"].toString().toDouble();
        double press = data["pressure"].toString().toDouble();
        double round = data["roundspeed"].toString().toDouble();
        QString time = data["timetamp"].toString();
        //4.更新tablewidget
        //(1)插入一个空白行
        ui->tableWidget->insertRow(0);
        //（2）空白行打打列 设置数据
        ui->tableWidget->setItem(0,0,new QTableWidgetItem(time));
        ui->tableWidget->setItem(0,1,new QTableWidgetItem(QString::number(tem)));
        ui->tableWidget->setItem(0,2,new QTableWidgetItem(QString::number(press)));
        ui->tableWidget->setItem(0,3,new QTableWidgetItem(QString::number(round)));

        if(ui->tableWidget->rowCount()>100)
            ui->tableWidget->removeRow(ui->tableWidget->rowCount()-1);
        //5.更新chart

        //总计点的个数
        int count = temSeries->count();
        //增加三个点
        temSeries->append(count,tem);
        pressSeries->append(count,press);
        roundSeries->append(count,round);
        //方法1
        adjustChartAxes();
//    方法2    //刷新图表 清空三条曲线
//        temSeries->clear();
//        pressSeries->clear();
//        roundSeries->clear();
//        //循环遍历表格中的数据，显示到图表中
//        for(int i=0;i<ui->tableWidget->rowCount();i++){
//            double tem = ui->tableWidget->item(i,1)->text().toDouble();
//            double press = ui->tableWidget->item(i,2)->text().toDouble();
//            double round = ui->tableWidget->item(i,3)->text().toDouble();
//            temSeries->append(i,tem);
//            pressSeries->append(i,press);
//            roundSeries->append(i,round);
//        }
      }
    }
void MainWindow::initTableWidget()
{   //设置列数
    ui->tableWidget->setColumnCount(4);//4列
    //设置表头
    QStringList headers = {"time","tem(°c)","press(MPa)","round(rpm)"};
    ui->tableWidget->setHorizontalHeaderLabels(headers);
    //选中一小格时默认选中一整行
    ui->tableWidget->setSelectionBehavior(QTableWidget::SelectRows);
    //最后一列宽度自适应
    ui->tableWidget->horizontalHeader()->setStretchLastSection(true);
}

void MainWindow::adjustChartAxes()
{
    // 动态调整X轴（显示最新100个数据点）
    //限制 X 轴显示范围，只保留最新的 100 个数据点，实现类似 “实时滚动” 的图表效果
    //当数据点总数count > 100时，将 X 轴范围设置为[count-100, count]，此时图表只展示最后 100 个数据点，前面的旧数据会被隐藏，实现 “只保留最新数据” 的效果。
    //当数据点总数不足 100 时，将 X 轴范围固定为[0, 100]，保证图表有一个稳定的初始显示区域
    int count = temSeries->count();
    QValueAxis *axisX = qobject_cast<QValueAxis*>(chart->axisX(temSeries));
    if (axisX) {
        if (count > 100) {
            axisX->setRange(count - 100, count); // 只显示最近100个点
        } else {
            axisX->setRange(0, 100); // 不足100个时显示0-100范围
        }
    }

    // 通用Y轴调整逻辑（给每个曲线添加边距，避免点贴边）
    // Lambda 表达式，封装了对 Y 轴范围的通用调整逻辑，目的是给曲线添加边距，避免数据点紧贴 Y 轴上下边缘，提升视觉可读性
    //参数1：待处理的数据系列，如温度、压力曲线  参数2：对应的Y轴
    auto adjustY = [](QLineSeries *series, QValueAxis *axis) {
        //如果数据系列为空、Y 轴为空，或者数据点数量小于 2（无法计算有效范围），则直接返回，不执行后续逻辑，避免异常
        if (!series || !axis || series->count() < 2) return;
        //先初始化minY（最小 Y 值）和maxY（最大 Y 值）为第一个数据点的 Y 坐标
        double minY = series->at(0).y(), maxY = minY;

        //找出所有数据点的 Y 轴最小值和最大值
        for (const auto &point : series->points()) {
            minY = qMin(minY, point.y());
            maxY = qMax(maxY, point.y());
        }
        //计算边距margin为数据极值差（maxY - minY）的 10%，保证边距与数据波动幅度成正比（数据波动大则边距大，波动小则边距小）
        double margin = (maxY - minY) * 0.1; // 10%边距
        //设置 Y 轴范围，上下边界分别为minY - margin和maxY + margin，从而让数据曲线在 Y 轴内有一定的留白，避免贴边
        axis->setRange(minY - margin, maxY + margin);
    };

    // 给三个曲线分别调整Y轴
    //分别对温度、压力、速度三个数据系列对应的 Y 轴进行调整
    adjustY(temSeries, qobject_cast<QValueAxis*>(chart->axisY(temSeries)));
    adjustY(pressSeries, qobject_cast<QValueAxis*>(chart->axisY(pressSeries)));
    adjustY(roundSeries, qobject_cast<QValueAxis*>(chart->axisY(roundSeries)));

    //触发图表视图的重绘，将上面所有的坐标轴调整结果立即渲染到界面上
    ui->chartView->update();
}
void MainWindow::initChart(){
    //创建三条曲线
    temSeries = new QLineSeries;
    pressSeries = new QLineSeries;
    roundSeries = new QLineSeries;
    temSeries->setColor(QColor(0,191,255));
    temSeries->setName("tem");
    pressSeries->setColor(QColor(255,69,0));
    pressSeries->setName("press");
    roundSeries->setColor(QColor(59,255,69));
    roundSeries->setName("round");
    //初始化图表
    chart = new QChart;
    //图表标题
    chart->setTitle("tem,pressure & roundspeed ");
    //曲线添加至图表
    chart->addSeries(temSeries);
    chart->addSeries(pressSeries);
    chart->addSeries(roundSeries);
    //创建x轴与y轴
    yAxis = new QValueAxis;
    yAxis2 = new QValueAxis;
    yAxis3 = new QValueAxis;
    xAxis = new QValueAxis;
    //给y轴设置数值，刻度，文本 三个y轴指代不同的变量
    yAxis->setRange(21.5,27.6);
    yAxis->setTickCount(5);//设置刻度的数量    yAxis->setLabelFormat("%d");//整数形式显示
    yAxis->setLabelFormat("%.1f");//浮点数形式显示
    yAxis->setTitleText("tem(°c)");

    yAxis2->setRange(6.86,7.80);
    yAxis2->setTickCount(5);
    yAxis2->setLabelFormat("%.2f");
    yAxis2->setTitleText("press(MPa)");

    yAxis3->setRange(3173.4,3444.6);
    yAxis3->setTickCount(5);
    yAxis3->setLabelFormat("%.1f");
    yAxis3->setTitleText("round(rpm)");
    //添加到图表中
    chart->addAxis(yAxis,Qt::AlignLeft);
    chart->addAxis(yAxis2,Qt::AlignRight);
    chart->addAxis(yAxis3,Qt::AlignRight);
    chart->addAxis(xAxis,Qt::AlignBottom);
    //x轴设置刻度，并进行绑定
    xAxis->setRange(0,100);
    xAxis->setTitleText("dataPoint");

    temSeries->attachAxis(xAxis);
    pressSeries->attachAxis(xAxis);
    roundSeries->attachAxis(xAxis);

    temSeries->attachAxis(yAxis);
    pressSeries->attachAxis(yAxis2);
    roundSeries->attachAxis(yAxis3);
    //设置图例
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    //显示图表
    ui->chartView->setChart(chart);
}
