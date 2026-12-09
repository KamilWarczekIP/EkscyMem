#ifndef CHART_H
#define CHART_H

#include <QtCharts>

struct Chart
{
    QChart *chart = nullptr;
    QChartView *chartView = nullptr;
    QLineSeries *series = nullptr;
    QValueAxis *axisX = nullptr;
    QValueAxis *axisY = nullptr;
};

enum class ChartTypes { Spectrum, Reactance, Induction, Capacitance };
enum class ChartStyle { Advanced, Simple };

#endif // CHART_H
