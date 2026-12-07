#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include "backend.hpp"
#include "spectrometerhandler.h"
#include <QMainWindow>
#include <QTimer>
#include <QtCharts>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void updateSpectrum(const QList<QPointF> &points);

private slots:
    void triggerHigh();
    void triggerLow();

    void on_pushButton_clicked();

    void on_checkBox_wlaczone_wymuszenie_checkStateChanged(const Qt::CheckState &arg1);

    void on_spinBox_dlugosc_imp_valueChanged(int arg1);

    void on_spinBox_interwal_valueChanged(int arg1);

    void on_pushButton_2_clicked();

    void on_pushButton_3_clicked();

    void on_pushButton_4_clicked();

private:
    Ui::MainWindow *ui;
    backend backend;
    SpectrometerHandler spectrometerHandler;
    QTimer triggerHealthCheck;
    QTimer triggerImpulseStart;
    QTimer triggerImpulseDuration;

    void generateChart();

    QChart *chart = nullptr;
    QChartView *chartView = nullptr;
    QLineSeries *series = nullptr;
    QValueAxis *axisX = nullptr;
    QValueAxis *axisY = nullptr;
};
#endif // MAINWINDOW_HPP
