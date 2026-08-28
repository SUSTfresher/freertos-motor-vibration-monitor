#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QSerialPortInfo>
#include <QIODevice>
#include <QVBoxLayout>
#include <QPainter>

namespace
{
constexpr int MaxDisplaySamples = 6000;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    serialPort = new QSerialPort(this);

    connect(
        serialPort,
        &QSerialPort::readyRead,
        this,
        &MainWindow::onSerialDataReceived
        );

    for (const QSerialPortInfo &portInfo :
         QSerialPortInfo::availablePorts())
    {
        ui->portComboBox->addItem(portInfo.portName());
    }

    chart = new QChart;
    chart->setTitle("MPU6050 加速度曲线");
    chart->legend()->setVisible(true);

    axSeries = new QLineSeries;
    aySeries = new QLineSeries;
    azSeries = new QLineSeries;

    rmsSeries = new QLineSeries;
    peakSeries = new QLineSeries;

    rmsSeries->setName("RMS");
    peakSeries->setName("Peak");

    axSeries->setName("Ax");
    aySeries->setName("Ay");
    azSeries->setName("Az");

    chart->addSeries(axSeries);
    chart->addSeries(aySeries);
    chart->addSeries(azSeries);

    chart->addSeries(rmsSeries);
    chart->addSeries(peakSeries);

    axisX = new QValueAxis;
    axisY = new QValueAxis;

    axisX->setTitleText("采样点");
    axisY->setTitleText("加速度");

    axisX->setRange(0, 200);
    axisY->setRange(-20000, 20000);

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    axSeries->attachAxis(axisX);
    axSeries->attachAxis(axisY);

    aySeries->attachAxis(axisX);
    aySeries->attachAxis(axisY);

    azSeries->attachAxis(axisX);
    azSeries->attachAxis(axisY);

    rmsSeries->attachAxis(axisX);
    rmsSeries->attachAxis(axisY);

    peakSeries->attachAxis(axisX);
    peakSeries->attachAxis(axisY);

    chartView = new QChartView(
        chart,
        ui->chartContainer
        );

    chartView->setRenderHint(QPainter::Antialiasing);

    QVBoxLayout *chartLayout =
        new QVBoxLayout(ui->chartContainer);

    chartLayout->setContentsMargins(0, 0, 0, 0);
    chartLayout->addWidget(chartView);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_connectButton_clicked()
{
    if (serialPort->isOpen())
    {
        serialPort->close();

        ui->connectButton->setText("连接串口");
        ui->statusLabel->setText("状态：未连接");

        return;
    }

    serialPort->setPortName(
        ui->portComboBox->currentText()
        );

    serialPort->setBaudRate(QSerialPort::Baud115200);
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setParity(QSerialPort::NoParity);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if (serialPort->open(QIODevice::ReadWrite))
    {
        ui->connectButton->setText("断开串口");

        ui->statusLabel->setText(
            "状态：已连接 " +
            serialPort->portName()
            );
    }
    else
    {
        ui->statusLabel->setText(
            "连接失败：" +
            serialPort->errorString()
            );
    }
}


void MainWindow::on_setSpeedButton_clicked()
{
    if (!serialPort->isOpen())
    {
        ui->statusLabel->setText("请先连接串口");
        return;
    }

    double speed = ui->speedSpinBox->value();

    QString command = QString("T%1\r\n")
                          .arg(speed, 0, 'f', 2);

    serialPort->write(command.toUtf8());

    ui->statusLabel->setText(
        "已发送：" + command.trimmed()
        );
}

void MainWindow::onSerialDataReceived()
{
    rxBuffer += serialPort->readAll();

    while (rxBuffer.contains('\n'))
    {
        int endIndex = rxBuffer.indexOf('\n');

        QByteArray line = rxBuffer.left(endIndex);
        rxBuffer.remove(0, endIndex + 1);

        line = line.trimmed();

        if (line.isEmpty())
        {
            continue;
        }

        QList<QByteArray> fields = line.split(',');

        if (fields.size() == 8 && fields[0] == "DATA")
        {
            bool okTarget;
            bool okAx;
            bool okAy;
            bool okAz;
            bool okDelta;
            bool okRms;
            bool okPeak;

            double target = fields[1].toDouble(&okTarget);
            double ax = fields[2].toDouble(&okAx);
            double ay = fields[3].toDouble(&okAy);
            double az = fields[4].toDouble(&okAz);
            double delta = fields[5].toDouble(&okDelta);
            double rms = fields[6].toDouble(&okRms);
            double peak = fields[7].toDouble(&okPeak);

            if (okTarget && okAx && okAy &&
                okAz && okDelta && okRms && okPeak)
            {
                axSeries->append(sampleIndex, ax);
                aySeries->append(sampleIndex, ay);
                azSeries->append(sampleIndex, az);

                rmsSeries->append(sampleIndex, rms);
                peakSeries->append(sampleIndex, peak);

                while (axSeries->count() > MaxDisplaySamples)
                {
                    axSeries->remove(0);
                    aySeries->remove(0);
                    azSeries->remove(0);
                    rmsSeries->remove(0);
                    peakSeries->remove(0);
                }

                sampleIndex++;

                int xMax = sampleIndex < MaxDisplaySamples
                               ? MaxDisplaySamples
                               : sampleIndex;

                int xMin = xMax - MaxDisplaySamples;

                axisX->setRange(0, MaxDisplaySamples);
                axisY->setRange(-20000, 20000);

                ui->statusLabel->setText(
                    QString("目标速度=%1  Ax=%2  Ay=%3  Az=%4")
                        .arg(target, 0, 'f', 2)
                        .arg(ax, 0, 'f', 0)
                        .arg(ay, 0, 'f', 0)
                        .arg(az, 0, 'f', 0)
                    );

                continue;
            }
        }

        // 处理 target = 10.00 等普通文本
        ui->statusLabel->setText(
            QString::fromUtf8(line)
            );
    }
}
