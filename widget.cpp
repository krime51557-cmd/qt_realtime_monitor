#include "widget.h"
#include "ui_widget.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    //构建子线程netThread
    netThread = new QThread(this);
    netWorker = new NetWorker;
    netWorker->moveToThread(netThread);
    connect(netThread, &QThread::finished, netWorker, &NetWorker::deleteLater);
    netThread->start();
    //构造父子线程联系
    connect(this, &Widget::requestConnect,    netWorker, &NetWorker::connectToServer);
    connect(this, &Widget::requestDisconnect, netWorker, &NetWorker::disconnectFromServer);
    connect(this, &Widget::requestSendCmd,    netWorker, &NetWorker::sendCommand);
    //受到数据打印log
    connect(netWorker, &NetWorker::sensorDataReady, this, &Widget::recvSensorDataReady);
    connect(netWorker, &NetWorker::connectedStateChanged, this, &Widget::recvConnectedStateChanged);
    connect(netWorker, &NetWorker::logMessage, this, &Widget::recvLogMessage);

    //图像构造函数plotWidget初始化
    ui->plotWidget->addGraph();
    ui->plotWidget->addGraph();
    ui->plotWidget->graph(0)->setPen(QPen(Qt::blue, 2));
    ui->plotWidget->graph(1)->setPen(QPen(Qt::green, 2));
    ui->plotWidget->graph(0)->setName("Temperature(℃)");
    ui->plotWidget->graph(1)->setName("Humidity(%)");
    ui->plotWidget->legend->setVisible(true);
    ui->plotWidget->legend->setFont(QFont("Sans", 7));          // 调小字体（最直接）
    ui->plotWidget->legend->setIconSize(16, 10);                // 缩短前面那段色条（默认 32x18）
    ui->plotWidget->legend->setMargins(QMargins(3, 2, 3, 2));   // 减小框内边距
    ui->plotWidget->legend->setRowSpacing(1);                   // 减小两行间距
    ui->plotWidget->xAxis->setLabel("time");
    ui->plotWidget->yAxis->setRange(0,100);
    ui->plotWidget->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

}

Widget::~Widget()
{
    netThread->quit();
    netThread->wait();
    delete ui;
}

void Widget::recvSensorDataReady(const float t, const float temp, const float humi)
{
    ui->logTextEdit->appendPlainText(
        QString("t=%1s | 温度=%2℃ | 湿度=%3%")
                .arg(t, 0, 'f', 1)
                .arg(temp, 0, 'f', 2)
                .arg(humi, 0, 'f', 2)
    );

    //绘制数据
    ui->plotWidget->graph(0)->addData(t, temp);
    ui->plotWidget->graph(1)->addData(t, humi);
    ui->plotWidget->xAxis->setRange(t - 10, t);
    ui->plotWidget->replot();

    //刷新图像
    img = QImage(320, 240, QImage::Format_RGB888);
    //设置温度报警阈值
    threshold = ui->thresholdSpinBox->value();
    isAlarm = (temp > threshold);
    //判断超温
    img.fill(isAlarm ? QColor(140, 30, 30) : QColor(20, 40, 80));
    if(isAlarm)
    {
        QPainter painter(& img);
        painter.setFont(QFont("Sans", 18, QFont::Bold));
        painter.setPen(QPen(Qt::yellow, 2));
        painter.drawText(img.rect(), Qt::AlignCenter, "ALARM: OVER TEMP");
    }
    //用 QPainter 在图上画动态扫描线 + 文字
    QPainter painter(&img);
    painter.setPen(QPen(Qt::green, 2));
    int x = (frameId * 3) % img.width();          // 绿色竖线循环从左扫到右
    painter.drawLine(x, 0, x, img.height());
    painter.setPen(Qt::white);
    painter.drawText(15, 25,
                     QString("Frame: #%1  Temp: %2 ℃")
                     .arg(frameId)
                     .arg(temp, 0, 'f', 1));
    painter.drawText(15, 50,
                     QString("Humi: %3 % Threshold:%4 ℃")
                     .arg(humi, 0, 'f', 1)
                     .arg(threshold, 0, 'f', 1));
    painter.end();
    ui->imageLabel->setPixmap(
                QPixmap::fromImage(img).scaled(ui->imageLabel->size()
                ,Qt::KeepAspectRatio));

    //文件暂存
    history.push_back({t, temp, humi});
    frameId ++;
}

void Widget::recvLogMessage(QString log)
{
    ui->logTextEdit->appendPlainText(log);
}

void Widget::recvConnectedStateChanged(bool connected)
{
    isConnected = connected;
    if(isConnected)
    {
        ui->connectButton->setText("Disconnect");
    }
    else
    {
        ui->connectButton->setText("Connect");
    }

}

void Widget::on_connectButton_clicked()
{
    if(!isConnected)
    {
        QString ip = ui->ipLineEdit->text();
        int port =  ui->portLineEdit->text().toUInt();
        emit requestConnect(ip, port);
    }

    else
    {
        emit requestDisconnect();
    }
}

void Widget::on_pauseButton_clicked()
{
    if(!isPaused)
    {
        emit requestSendCmd("CMD:PAUSE");
        ui->pauseButton->setText("Resume");
    }
    else
    {
        emit requestSendCmd(("CMD:RESUME"));
        ui->pauseButton->setText("Pause");
    }
    isPaused = !isPaused;
}

void Widget::on_exportButton_clicked()
{
    if(history.empty())
    {
        QMessageBox::information(this, "Tip", "NO DATA！");
        return;
    }
    //获取当前文件路径
    QString path = QFileDialog::getSaveFileName(this, "export CSV", "sensor_data.csv", "CSV Files (*.csv)");
    if (path.isEmpty()) return;

    //创建并打开文件
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this ,"error", "can not open file");
        return;
    }

    QTextStream out(&file);
    out << "time_s,temp_c,humi_pct\n";
    for (const auto &data : history)
    {
        out << QString("%1,%2,%3\n")
               .arg(data.t, 0, 'f', 1)
               .arg(data.temp, 0, 'f', 2)
               .arg(data.humi, 0, 'f', 2);
    }

    file.close();
    ui->logTextEdit->appendPlainText(
                QString("已导出 %1 条数据到: %2")
                .arg(history.size())
                .arg(path));
}
