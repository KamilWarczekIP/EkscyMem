#include "mainwindow.hpp"
#include "ui_mainwindow.h"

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
        triggerHealthCheck.stop();
        triggerImpulseDuration.start();
        backend.send("DISP:WIND:STAT ON\n");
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

