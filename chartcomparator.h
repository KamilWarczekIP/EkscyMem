#ifndef CHARTCOMPARATOR_H
#define CHARTCOMPARATOR_H

#include <QDialog>
#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>
#include <QTreeWidgetItem>
#include <QPushButton>
#include <QColor>
#include <QVector>
#include <QPointF>
#include <QMap>

namespace Ui {
class ChartComparator;
}

class ChartComparator : public QDialog
{
    Q_OBJECT

public:
    explicit ChartComparator(QWidget *parent = nullptr);
    ~ChartComparator();

private slots:
    void on_pushButton_openCsv_clicked();
    void on_pushButton_clearAll_clicked();
    void onTreeItemChanged(QTreeWidgetItem *item, int column);
    void onTreeCurrentItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous);

private:
    struct MeasurementRecord {
        QString fileName;
        QString label;
        int nr = 0;
        double timeSec = 0.0;
        double voltage = 0.0;
        double current = 0.0;
        double reactance = 0.0;
        double inductance = 0.0;
        double capacitance = 0.0;
        bool hasLC = false;

        QVector<QPointF> spectrumPoints;
        QColor color;
        QLineSeries *activeSeries = nullptr;
        QPushButton *colorButton = nullptr;
    };

    Ui::ChartComparator *ui;

    QChart *chartSpectrum = nullptr;
    QValueAxis *axisX = nullptr;
    QValueAxis *axisY = nullptr;

    QMap<QTreeWidgetItem*, MeasurementRecord> recordsMap;
    QTreeWidgetItem *highlightedItem = nullptr;
    int colorIndex = 0;

    void setupChart();
    void loadCsvFile(const QString &filePath);
    void selectAndHighlightRecord(QTreeWidgetItem *item);
    void updateDetailsPanel(const MeasurementRecord &rec);
    void clearDetailsPanel();
    void updateChartAxes();
    QColor nextDefaultColor();
};

#endif // CHARTCOMPARATOR_H