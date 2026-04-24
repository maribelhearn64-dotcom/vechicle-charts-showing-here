#include "clientthreadtask.h"

ClientThreadTask::ClientThreadTask(qintptr sockfd,QObject *parent):QObject(parent), sockfd(sockfd)
{

}

void ClientThreadTask::run()
{
//run函数的逻辑功能：与客户端通信的功能逻辑
//客户端不断开连接 run不可以执行结束 这里有一个事件循环

    //1.通过传来的套接字获取套接字
    socket.setSocketDescriptor(sockfd);
    //2.开启事件循环while
    loop = new QEventLoop(this);
    rand = QRandomGenerator::global();
    //创建定时器对象
    timer = new QTimer;
    //配置一个定时器的信号与槽 1秒时间到时 发出timeout
    connect(timer,&QTimer::timeout,
            [this](){//1秒时间到 发出timeout
        //封装一条json字符串 发给客户端
        QJsonObject data = generatorData();
        QJsonDocument doc;

        doc.setObject(data);

        QByteArray arr = doc.toJson(QJsonDocument::Compact)+'\n';

        QString str(arr);

        emit logMessage(str);

        socket.write(arr);
        socket.flush();
    }
                );
    //定时器每隔1秒执行一次
    timer->start(1000);//毫秒为单位
    //3.客户端是否断开连接 socket发出disconnected
    connect(&socket,&QTcpSocket::disconnected,this,&ClientThreadTask::slots_disconnected);
    loop->exec();//开启事件循环，不再往下执行
    //客户端断开连接，才可以执行到这
    loop->deleteLater();

}

QJsonObject ClientThreadTask::generatorData()
{
    //创建json格式对象
    QJsonObject data;
    //生成随机数据
    static double tem = 25.0,press = 5.00,round = 3000.00;
    tem += (rand->generateDouble()-0.5)*2;
    press += (rand->generateDouble()-0.5)*0.5;
    round += (rand->generateDouble()-0.5)*100;

    tem = qBound(21.5,tem,27.6);
    press = qBound(6.86,press,7.80);
    round = qBound(3173.4,round,3444.6);
    //data插入4组键值对
    data.insert("temperature",QString::number(tem,'f',1));
    data.insert("pressure",QString::number(press,'f',2));
    data.insert("roundspeed",QString::number(round,'f',1));
    data.insert("timetamp",QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));

    return data;
}

void ClientThreadTask::slots_disconnected()
{
    //关闭连接
    socket.close();
    //退出事件循环
    if(loop->isRunning())
        loop->quit();
    //主线程界面显示一句话：客户端断开连接
    emit logMessage("client disconnect...");
}
