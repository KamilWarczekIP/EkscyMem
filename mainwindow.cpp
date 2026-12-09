#include "mainwindow.hpp"
#include "ui_mainwindow.h"
#include <QChart>
#include "chartcomparator.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , backend{}
    , triggerImpulseStart{}
    , triggerImpulseDuration{}
    , triggerHealthCheck{}
{
    ui->setupUi(this);
    setWindowTitle("EkscyMem");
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

    statusZasilacz = new QLabel(this);
    statusSpektrometr = new QLabel(this);
    statusRLC = new QLabel(this);



    connect(ui->actionOtworz_porownywarke, &QAction::triggered, this, [this]() {
        auto *comparator = new ChartComparator(this);
        comparator->setAttribute(Qt::WA_DeleteOnClose); // zwolni pamięć po zamknięciu okna
        comparator->show(); // show() pozwala korzystać z głównego okna i porównywarki równocześnie
    });

    ustawStatusUrzadzenia(statusZasilacz, "Zasilacz", false);
    ustawStatusUrzadzenia(statusSpektrometr, "Spektrometr", false);
    ustawStatusUrzadzenia(statusRLC, "Mostek RLC", false);

    ui->statusbar->addPermanentWidget(statusZasilacz);
    ui->statusbar->addPermanentWidget(statusSpektrometr);
    ui->statusbar->addPermanentWidget(statusRLC);

    charts_map = {};

    charts_map.insert({ChartTypes::Spectrum, generateChart("Wykres widma", "Długość fali [nm]", "Intensywność [zliczenia]", ui->verticalLayout_wykres_widmo, ChartStyle::Advanced, 200.0, 1100.0, 0.0, 65535.0)});
    charts_map.insert({ChartTypes::Reactance, generateChart("Wykres reaktancji", "Czas [s]", "Reaktancja [Ω]", ui->verticalLayout_wykres_reaktancja, ChartStyle::Simple, 0.0, 60.0, -100.0, 100.0)});
    charts_map.insert({ChartTypes::Induction, generateChart("Wykres indukcyjności", "Czas [s]", "Indukcyjność [mH]", ui->verticalLayout_wykres_indukcja, ChartStyle::Simple, 0.0, 60.0, 0.0, 100.0)});
    charts_map.insert({ChartTypes::Capacitance, generateChart("Wykres pojemności elektrycznej", "Czas [s]", "Pojemność [nF]", ui->verticalLayout_wykres_pojemnosc, ChartStyle::Simple, 0.0, 60.0, 0.0, 100.0)});
}

Chart MainWindow::generateChart(const QString& title, const QString& axisXText, const QString& axisYText, QVBoxLayout* layout, ChartStyle style, double minX, double maxX, double minY, double maxY)
{
    Chart chart;
    chart.chart = new QChart();
    chart.series = new QLineSeries(chart.chart);
    chart.series->setName(title);

    QPen pen(QColor(0, 210, 255));
    pen.setWidth(2);
    chart.series->setPen(pen);

    chart.chart->addSeries(chart.series);
    chart.chart->setTitle(title);
    chart.chart->setTheme(QChart::ChartThemeDark);
    chart.chart->setAnimationOptions(QChart::NoAnimation);
    chart.chart->legend()->hide();

    chart.axisX = new QValueAxis(chart.chart);
    chart.axisX->setTitleText(axisXText);
    chart.axisX->setRange(minX, maxX);

    chart.axisY = new QValueAxis(chart.chart);
    chart.axisY->setTitleText(axisYText);
    chart.axisY->setRange(minY, maxY);

    if (style == ChartStyle::Advanced) {
        chart.series->setUseOpenGL(true);
        chart.chart->setMargins(QMargins(10, 10, 10, 10));

        chart.axisX->setTickCount(10);
        chart.axisX->setMinorTickCount(4);
        chart.axisX->setLabelFormat("%.0f");

        chart.axisY->setTickCount(6);
        chart.axisY->setMinorTickCount(1);
        chart.axisY->setLabelFormat("%.0f");
    } else {
        chart.series->setUseOpenGL(false);
        chart.chart->setMargins(QMargins(4, 4, 4, 4));

        chart.axisX->setTickCount(4);
        chart.axisX->setMinorTickCount(0);
        chart.axisX->setLabelFormat("%.0f");

        chart.axisY->setTickCount(5);
        chart.axisY->setMinorTickCount(0);
        chart.axisY->setLabelFormat("%.2f");
    }

    chart.chart->addAxis(chart.axisX, Qt::AlignBottom);
    chart.chart->addAxis(chart.axisY, Qt::AlignLeft);
    chart.series->attachAxis(chart.axisX);
    chart.series->attachAxis(chart.axisY);

    chart.chartView = new QChartView(chart.chart, this);
    chart.chartView->setRenderHint(QPainter::Antialiasing);
    chart.chartView->setRubberBand(QChartView::RectangleRubberBand);

    layout->addWidget(chart.chartView);

    return chart;
}

void MainWindow::updateSpectrum(const QList<QPointF> &points)
{
    if (!charts_map[ChartTypes::Spectrum].series || points.isEmpty()) return;

    charts_map[ChartTypes::Spectrum].series->replace(points);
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
    charts_map[ChartTypes::Spectrum].series->append(spectrometerHandler.getDarkSpectrum());
}


void MainWindow::on_pushButton_4_clicked()
{
    spectrometerHandler.captureReferenceSpectrum();
    charts_map[ChartTypes::Spectrum].series->append(spectrometerHandler.getReferenceSpectrum());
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

void MainWindow::ustawStatusUrzadzenia(QLabel *label, const QString &nazwa, bool polaczono)
{
    if (polaczono) {
        label->setText(QString("  ● %1: Połączono  ").arg(nazwa));
        label->setStyleSheet("color: #2ecc71; font-weight: bold;"); // zielony
    } else {
        label->setText(QString("  ● %1: Rozłączono  ").arg(nazwa));
        label->setStyleSheet("color: #e74c3c;"); // czerwony
    }
}
