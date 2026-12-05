#ifndef CHARTCOMPARATOR_H
#define CHARTCOMPARATOR_H

#include <QDialog>
#include <QChart>
#include <qchartview.h>
#include <qlineseries.h>
#include <qvalueaxis.h>

namespace Ui {
class ChartComparator;
}

class ChartComparator : public QDialog
{
    Q_OBJECT

public:
    explicit ChartComparator(QWidget *parent = nullptr);
    ~ChartComparator();

private:
    Ui::ChartComparator *ui;

    void prepareOptionsSection();
    void prepareResultsSection();
    void prepareChart();

    QChart *chart = nullptr;
    QChartView *chartView = nullptr;
    QLineSeries *series = nullptr;
    QValueAxis *axisX = nullptr;
    QValueAxis *axisY = nullptr;
};

#endif // CHARTCOMPARATOR_H
