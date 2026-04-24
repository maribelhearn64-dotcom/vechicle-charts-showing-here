#ifndef SERVER_H
#define SERVER_H

#include <QMainWindow>
//服务器对象：开始监听 客户端连接
#include <QTcpServer>
#include <QTcpSocket>
#include <QNetworkInterface>

QT_BEGIN_NAMESPACE
namespace Ui { class Server; }
QT_END_NAMESPACE

class Server : public QMainWindow
{
    Q_OBJECT

public:
    Server(QWidget *parent = nullptr);
    ~Server();

private slots:
    void on_pushButton_clicked();
    void slots_newConnection();
private:
    Ui::Server *ui;
    QTcpServer* server;
};
#endif // SERVER_H
