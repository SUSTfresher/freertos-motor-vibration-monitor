#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QByteArray>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_connectButton_clicked();
    void onSerialDataReceived();
    void on_setSpeedButton_clicked();

private:
    Ui::MainWindow *ui;
    QSerialPort *serialPort;
    QByteArray rxBuffer;

    QChart *chart;
    QChartView *chartView;

    QLineSeries *axSeries;
    QLineSeries *aySeries;
    QLineSeries *azSeries;
    QLineSeries *rmsSeries;
    QLineSeries *peakSeries;

    QValueAxis *axisX;
    QValueAxis *axisY;

    int sampleIndex = 0;
};
#endif // MAINWINDOW_H
