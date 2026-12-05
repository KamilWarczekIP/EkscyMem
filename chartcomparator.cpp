#include "chartcomparator.h"
#include "ui_chartcomparator.h"

ChartComparator::ChartComparator(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ChartComparator)
{
    ui->setupUi(this);

    prepareOptionsSection();
    prepareOptionsSection();
    prepareChart();
}

ChartComparator::~ChartComparator()
{
    delete ui;
}

void ChartComparator::prepareChart(){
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

    //ui->verticalLayout_wykres->addWidget(chartView);
}

void ChartComparator::prepareOptionsSection(){

}

void ChartComparator::prepareResultsSection(){

}
