#include "server.h"
#include "ui_server.h"

#include "clientthreadtask.h"
#include <QThreadPool>
Server::Server(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Server)
{
    ui->setupUi(this);
    server = new QTcpServer(this);
    //下拉菜单显示ip地址
    //返回值是存储地址的容器
    QList<QHostAddress> list = QNetworkInterface::allAddresses();
    //遍历容器
    for(auto addr:list){
        if(addr.protocol() == QAbstractSocket::IPv4Protocol){
            ui->comboBox->addItem(addr.toString());
        }
    }
}

Server::~Server()
{
    delete ui;
}


void Server::on_pushButton_clicked()
{
    server->listen(QHostAddress::Any,12345);

    connect(server,&QTcpServer::newConnection,this,
            &Server::slots_newConnection);
}

void Server::slots_newConnection()
{
    ui->textBrowser->append("server connect succ!!!");
    //单链接服务器 从当前连接中 获取客户端的套接字 直接和客户端进行通信
    qintptr sockfd = server->nextPendingConnection()->socketDescriptor();
    //多连接的并发服务器
    ClientThreadTask* task = new ClientThreadTask(sockfd);
    //任务可以设定自动回收
    task->setAutoDelete(true);
    //配置自定义信号与槽
    connect(task,&ClientThreadTask::logMessage,
            //lambda函数作为槽函数 接收一个字符串类型的参数
            [this](QString msg){
        ui->textBrowser->append(msg);
        }
            );
    //2.将任务类交给qt框架写好的线程池
    QThreadPool::globalInstance()->start(task);
}
