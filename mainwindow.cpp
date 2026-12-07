#include "mainwindow.hpp"
#include "ui_mainwindow.h"
#include <QChart>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , backend{}
    , triggerImpulseStart{}
    , triggerImpulseDuration{}
    , triggerHealthCheck{}
{
    ui->setupUi(this);
    QObject::connect(&triggerImpulseStart, &QTimer::timeout, this, &MainWindow::triggerHigh);
    QObject::connect(&triggerImpulseDuration, &QTimer::timeout, this, &MainWindow::triggerLow);
    // QObject::connect(&triggerHealthCheck, &QTimer::timeout, this, [this](){
    //     if(backend.testConn())
    //         ui->checkBox_pol_zasilacz->setCheckState(Qt::Checked);
    //     else
    //         ui->checkBox_pol_zasilacz->setCheckState(Qt::Unchecked);
    // });
    triggerImpulseStart.setTimerType(Qt::PreciseTimer);
    triggerImpulseDuration.setTimerType(Qt::PreciseTimer);
    triggerImpulseStart.setInterval(ui->spinBox_interwal->value());
    triggerImpulseDuration.setInterval(ui->spinBox_dlugosc_imp->value());
    triggerHealthCheck.setInterval(500);
    triggerHealthCheck.start();
    generateChart();

}

void MainWindow::generateChart()
{
    series = new QLineSeries(this);
    series->setName("Wykres widma");
    series->setUseOpenGL(true);

    QPen pen(QColor(0, 210, 255));
    pen.setWidth(2);
    series->setPen(pen);

    chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Widmo optyczne");
    chart->setTheme(QChart::ChartThemeDark);
    chart->setAnimationOptions(QChart::NoAnimation);
    chart->legend()->hide();
    chart->setMargins(QMargins(10, 10, 10, 10));

    axisX = new QValueAxis(this);
    axisX->setTitleText("Długość fali [nm]");
    axisX->setRange(200.0, 1100.0);
    axisX->setTickCount(10);
    axisX->setMinorTickCount(4);
    axisX->setLabelFormat("%.0f");

    axisY = new QValueAxis(this);
    axisY->setTitleText("Intensywność [zliczenia]");
    axisY->setRange(0.0, 65535.0);
    axisY->setTickCount(6);
    axisY->setLabelFormat("%.0f");

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);

    chartView = new QChartView(chart, this);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setRubberBand(QChartView::RectangleRubberBand);

    ui->verticalLayout_wykres->addWidget(chartView);
}

void MainWindow::updateSpectrum(const QList<QPointF> &points)
{
    if (!series || points.isEmpty()) return;

    series->replace(points);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::triggerLow()
{
    triggerImpulseDuration.stop();
    triggerImpulseStart.start();
    qDebug() << "LOW";
    backend.send("DISP:WIND:TEXT:DATA \"OFF :(\"\n"
                 "OUTP OFF\n"
                 );
}

void MainWindow::triggerHigh()
{
    triggerImpulseStart.stop();
    triggerImpulseDuration.start();
    qDebug() << "HIGH";
    backend.send(QString(                      // Reset urządzenia
                     "DISP:WIND:TEXT:DATA \"Dzieje sie!\"\n"
                     "VOLT %1\n"
                     "CURR 0.1\n"
                     "INIT:CONT ON\n"
                     "TRIG:SOUR IMM\n"
                     "OUTP ON\n"
                     )
                     .arg(static_cast<double>(ui->spinBox_3amplitudanapiecia->value()) / 1000.0)
                 );
}

void MainWindow::on_pushButton_clicked()
{

    ui->pushButton->setText(backend.receive("*IDN?\n").value_or("Error"));
}


void MainWindow::on_checkBox_wlaczone_wymuszenie_checkStateChanged(const Qt::CheckState &arg1)
{
    qDebug() << "PARAMS:";
    qDebug() << static_cast<double>(ui->spinBox_3amplitudanapiecia->value()) / 1000.0;
    qDebug() << static_cast<double>(ui->spinBox_dlugosc_imp->value()) / 1000.0;
    qDebug() << static_cast<double>(ui->spinBox_interwal->value()) / 1000.0;

    if(arg1 == Qt::CheckState::Checked)
    {
        measurementNumber = 0;
        measurementTimer.start();

        triggerHealthCheck.stop();
        triggerImpulseDuration.start();
        backend.send("DISP:WIND:STAT ON\n");
        takeAndSaveMeasurement();
    } else {
        triggerImpulseDuration.stop();
        triggerImpulseStart.stop();
        backend.send("DISP:WIND:STAT OFF\n"
                     "OUTP OFF\n");
        triggerHealthCheck.start();
    }
}


void MainWindow::on_spinBox_dlugosc_imp_valueChanged(int arg1)
{
    triggerImpulseDuration.setInterval(arg1);
}


void MainWindow::on_spinBox_interwal_valueChanged(int arg1)
{
    triggerImpulseStart.setInterval(arg1);

}

void MainWindow::on_pushButton_2_clicked()
{
    spectrometerHandler.connectDevice(200);
}

void MainWindow::on_pushButton_3_clicked()
{
    spectrometerHandler.captureDarkSpectrum();
    series->append(spectrometerHandler.getDarkSpectrum());
}


void MainWindow::on_pushButton_4_clicked()
{
    spectrometerHandler.captureReferenceSpectrum();
    series->append(spectrometerHandler.getReferenceSpectrum());
}

//dla testa zainicjowalem natezenie i wygenerowalem kilka punktow
void MainWindow::takeAndSaveMeasurement()
{
    if (!ui->checkBox_wlaczone_wymuszenie->isChecked()) return;

    double voltage = static_cast<double>(ui->spinBox_3amplitudanapiecia->value()) / 1000.0;
    double current = 0.05;
    double reactance = (current != 0.0) ? (voltage / current) : 0.0;

    QList<QPointF> spec;
    if (spectrometerHandler.isConnected()) {
        if (spectrometerHandler.captureSampleSpectrum()) {
            spec = spectrometerHandler.getLastSampleSpectrum();
        }
    } else {
        for (int wl = 350; wl <= 355; ++wl) {
            spec.append(QPointF(wl, 1000.0 + wl));
        }
    }

    if (!spec.isEmpty()) {
        csv.addRow(++measurementNumber, measurementTimer.elapsed(), voltage, current, reactance, spec);
        updateSpectrum(spec);
    }

    QTimer::singleShot(50, this, &MainWindow::takeAndSaveMeasurement);
}
