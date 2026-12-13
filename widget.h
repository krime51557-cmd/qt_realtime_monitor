#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include "networker.h"
#include <vector>
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

signals:
    void requestConnect(QString ip, int port);
    void requestDisconnect();
    void requestSendCmd(QString cmd);


public slots:
    void recvSensorDataReady(const float t, const float temp, const float humi);
    void recvConnectedStateChanged(bool connected);
    void recvLogMessage(QString log);

private slots:
    void on_connectButton_clicked();

    void on_pauseButton_clicked();

    void on_exportButton_clicked();

private:
    Ui::Widget *ui;
    NetWorker *netWorker = nullptr;
    QThread *netThread = nullptr;
    bool isConnected = false;
    bool isPaused = false;
    QImage img;
    int frameId = 0;
    bool isAlarm = false;
    float threshold = 0;
    struct SampleRecord
    {
        float t;
        float temp;
        float humi;
    };
    std::vector<SampleRecord> history;

};
#endif // WIDGET_H
