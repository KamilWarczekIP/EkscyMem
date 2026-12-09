#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include "backend.hpp"
#include "spectrometerhandler.h"
#include "csvhandler.h"
#include <QMainWindow>
#include <QTimer>
#include <QtCharts>
#include <QElapsedTimer>
#include "Chart.h"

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
    void takeAndSaveMeasurement();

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
    csvHandler csv{"pomiary.csv"};
    QTimer triggerHealthCheck;
    QTimer triggerImpulseStart;
    QTimer triggerImpulseDuration;
    QElapsedTimer measurementTimer;
    Chart generateChart(const QString& title, const QString& axisXText, const QString& axisYText,QVBoxLayout* layout, ChartStyle style, double minX, double maxX, double minY, double maxY);
    int measurementNumber = 0;

    std::map<ChartTypes, Chart> charts_map;

    QLabel *statusZasilacz = nullptr;
    QLabel *statusSpektrometr = nullptr;
    QLabel *statusRLC = nullptr;

    void ustawStatusUrzadzenia(QLabel *label, const QString &nazwa, bool polaczono);
};
#endif // MAINWINDOW_HPP
