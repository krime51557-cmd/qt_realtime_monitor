#include "networker.h"

NetWorker::NetWorker(QObject *parent) : QObject(parent)
{

}

void NetWorker::connectToServer(const QString &ip, int port)
{
    if(!socket)
    {
        socket = new QTcpSocket(this);
        //连接自子线程
        connect(socket, &QTcpSocket::connected, [this]()
        {
            emit connectedStateChanged(true);
            emit logMessage("连接模拟下位机");
        });
        //断开子线程
        connect(socket, &QTcpSocket::disconnected, [this]()
        {
            recvBuffer.clear();
            emit connectedStateChanged(false);
            emit logMessage("连接已断开");
        });
        //拆包后发送数据
        connect(socket, &QTcpSocket::readyRead, this, &NetWorker::onReadyRead);
    }
    socket->connectToHost(ip,port);

}

void NetWorker::disconnectFromServer()
{
    if (socket != nullptr)
    {
        socket->disconnectFromHost();
        recvBuffer.clear();
    }
}

void NetWorker::sendCommand(const QString &cmd)
{
    if (socket && socket->state() == QTcpSocket::ConnectedState)
    {
        socket->write((cmd + "\n").toUtf8());
    };
}

void NetWorker::onReadyRead()
{
    recvBuffer.append(socket->readAll());
    int idx = 1;
    float t = 0;
    float temp = 0;
    float humi = 0;
    while ((idx = recvBuffer.indexOf("\n")) != -1)
    {
        QByteArray line = recvBuffer.left(idx).trimmed();//去掉前后空格和回车
        recvBuffer.remove(0,idx + 1);
        QList<QByteArray> parts = line.split(',');
        //拆解数据
        if(parts.size() == 4 && parts[0] == "DATA")
        {
            t = parts[1].toFloat();
            temp = parts[2].toFloat();
            humi = parts[3].toFloat();
            emit sensorDataReady(t, temp, humi) ;
        }
    }
}


