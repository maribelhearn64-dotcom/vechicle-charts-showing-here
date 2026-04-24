#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QChart>
#include <QTcpSocket>
#include <QChartView>
//曲线
#include <QLineSeries>
//轴
#include <QValueAxis>//数值轴
#include <QBarCategoryAxis>//分类轴
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

QT_CHARTS_USE_NAMESPACE
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pushButton_clicked();
    void slots_readyRead();//处理接收到的服务器消息
private:
    Ui::MainWindow *ui;
    QTcpSocket* socket;
    //初始化图表
    void initChart();
    //图表对象
    QChart* chart;
    //曲线对象
    QLineSeries* temSeries;
    QLineSeries* pressSeries;
    QLineSeries* roundSeries;
    //x y轴对象
    QValueAxis* yAxis;
    QValueAxis* yAxis2;
    QValueAxis* yAxis3;
    QValueAxis* xAxis;
    //初始化表格
    void initTableWidget();
    //曲线的优化调整
    void adjustChartAxes();

};
#endif // MAINWINDOW_H
