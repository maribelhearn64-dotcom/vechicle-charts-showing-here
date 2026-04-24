#ifndef CLIENTTHREADTASK_H
#define CLIENTTHREADTASK_H

#include <QObject>
#include <QRunnable>
#include <QTcpSocket>

#include <QEventLoop>//事件循环
#include <QRandomGenerator>//随机数生成器
//项目中的通信协议：json格式字符串
#include <QJsonObject>//保存键值对
#include <QJsonDocument>//键值对变为序列化 可传输的形式
#include <QDateTime>

#include <QTimer>//qt定时器 负责每间隔疫苗给客户端发一条数据
//任务类：线程池中有意见创建好的线程：线程要执行的逻辑功能需要自己添加
//当前类的身份相当于 线程需要执行的任务

//要求：1.继承qrunnable 2.必须重写父类纯虚函数run
class ClientThreadTask : public QObject,public QRunnable
{
    Q_OBJECT
public:
    explicit ClientThreadTask(qintptr sockfd,QObject *parent = nullptr);
    //run函数在的逻辑为 线程要执行的逻辑

    void run() override;
    //保存套接字描述符
    qintptr sockfd;
    //客户端的套接字
    QTcpSocket socket;
    //事件循环对象
    QEventLoop* loop;
    //随机数的对象
    QRandomGenerator* rand;
    //定时器对象
    QTimer* timer;
    //服务器生成待发送给客户端的json格式数据（封装json字符串）
    QJsonObject generatorData();
public slots:
    void slots_disconnected();

signals:
    void logMessage(QString msg);
};

#endif // CLIENTTHREADTASK_H
