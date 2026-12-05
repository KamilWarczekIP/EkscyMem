#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include "backend.hpp"
#include <QMainWindow>
#include <QTimer>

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

private slots:
    void triggerHigh();
    void triggerLow();

    void on_pushButton_clicked();

    void on_checkBox_wlaczone_wymuszenie_checkStateChanged(const Qt::CheckState &arg1);

    void on_spinBox_dlugosc_imp_valueChanged(int arg1);

    void on_spinBox_interwal_valueChanged(int arg1);

private:
    Ui::MainWindow *ui;
    backend backend;
    QTimer triggerHealthCheck;
    QTimer triggerImpulseStart;
    QTimer triggerImpulseDuration;
};
#endif // MAINWINDOW_HPP
