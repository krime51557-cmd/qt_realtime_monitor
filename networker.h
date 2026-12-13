#ifndef NETWORKER_H
#define NETWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QString>

class NetWorker : public QObject
{
    Q_OBJECT
public:
    explicit NetWorker(QObject *parent = nullptr);

signals:
    void connectedStateChanged(bool connected);
    void sensorDataReady(const float t, const float temp, const float humi);
    void logMessage(const QString $msg);

public slots:
    void connectToServer(const QString &ip, int port);
    void disconnectFromServer();
    void sendCommand(const QString &cmd);
    void onReadyRead();

private:
    QTcpSocket *socket = nullptr;
    QByteArray recvBuffer;



};

#endif // NETWORKER_H
