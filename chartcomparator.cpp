#include "chartcomparator.h"
#include "ui_chartcomparator.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QColorDialog>
#include <QMessageBox>
#include <QHeaderView>
#include <algorithm>

ChartComparator::ChartComparator(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ChartComparator)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() | Qt::WindowMaximizeButtonHint);

    ui->treeWidget_files->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->treeWidget_files->header()->setSectionResizeMode(1, QHeaderView::Fixed);
    ui->treeWidget_files->setColumnWidth(1, 55);

    setupChart();

    connect(ui->treeWidget_files, &QTreeWidget::itemChanged,
            this, &ChartComparator::onTreeItemChanged);
    connect(ui->treeWidget_files, &QTreeWidget::currentItemChanged,
            this, &ChartComparator::onTreeCurrentItemChanged);
}

ChartComparator::~ChartComparator()
{
    delete ui;
}

void ChartComparator::setupChart()
{
    chartSpectrum = new QChart();
    chartSpectrum->setTitle("Porównanie widm optycznych");
    chartSpectrum->setTheme(QChart::ChartThemeDark);
    chartSpectrum->setAnimationOptions(QChart::NoAnimation);
    chartSpectrum->legend()->setVisible(true);
    chartSpectrum->legend()->setAlignment(Qt::AlignRight);
    chartSpectrum->setMargins(QMargins(8, 8, 8, 8));

    axisX = new QValueAxis(chartSpectrum);
    axisX->setTitleText("Długość fali [nm]");
    axisX->setRange(350.0, 1100.0);
    axisX->setTickCount(10);
    axisX->setMinorTickCount(4);
    axisX->setLabelFormat("%.0f");

    axisY = new QValueAxis(chartSpectrum);
    axisY->setTitleText("Intensywność [zliczenia]");
    axisY->setRange(0.0, 65535.0);
    axisY->setTickCount(6);
    axisY->setLabelFormat("%.0f");

    chartSpectrum->addAxis(axisX, Qt::AlignBottom);
    chartSpectrum->addAxis(axisY, Qt::AlignLeft);

    auto *view = new QChartView(chartSpectrum, this);
    view->setRenderHint(QPainter::Antialiasing);
    view->setRubberBand(QChartView::RectangleRubberBand);
    ui->verticalLayout_chart_spectrum->addWidget(view);
}

void ChartComparator::on_pushButton_openCsv_clicked()
{
    QStringList filePaths = QFileDialog::getOpenFileNames(
        this,
        "Wybierz pliki pomiarowe CSV",
        QString(),
        "Pliki CSV (*.csv);;Wszystkie pliki (*.*)"
        );

    for (const QString &path : filePaths) {
        loadCsvFile(path);
    }
}

void ChartComparator::on_pushButton_clearAll_clicked()
{
    ui->treeWidget_files->blockSignals(true);
    ui->treeWidget_files->clear();
    ui->treeWidget_files->blockSignals(false);

    chartSpectrum->removeAllSeries();
    recordsMap.clear();
    highlightedItem = nullptr;
    colorIndex = 0;
    clearDetailsPanel();
}

void ChartComparator::loadCsvFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Błąd", "Nie udało się otworzyć pliku:\n" + filePath);
        return;
    }

    QFileInfo fi(filePath);
    QString baseName = fi.baseName();

    auto *fileItem = new QTreeWidgetItem(ui->treeWidget_files);
    fileItem->setText(0, fi.fileName());
    fileItem->setToolTip(0, filePath);
    QFont boldFont = fileItem->font(0);
    boldFont.setBold(true);
    fileItem->setFont(0, boldFont);

    QVector<double> headerWavelengths;
    bool hasLCColumns = false;
    int spectrumStartCol = 5;

    ui->treeWidget_files->blockSignals(true);

    QTextStream in(&file);
    int loadedCount = 0;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        QStringList cols = line.split(';');
        if (cols.size() < 6) continue;

        bool okNr = false;
        int nr = cols[0].toInt(&okNr);
        if (!okNr) {
            if (cols.size() > 7 && cols[5].contains("Inductance", Qt::CaseInsensitive)) {
                hasLCColumns = true;
                spectrumStartCol = 7;
            }
            for (int i = spectrumStartCol; i < cols.size(); ++i) {
                bool okWl = false;
                double wl = cols[i].toDouble(&okWl);
                if (okWl) headerWavelengths.append(wl);
            }
            continue;
        }

        MeasurementRecord rec;
        rec.fileName = fi.fileName();
        rec.nr = nr;
        rec.timeSec = cols[1].toDouble() / 1000.0;
        rec.voltage = cols[2].toDouble();
        rec.current = cols[3].toDouble();
        rec.reactance = cols[4].toDouble();
        rec.hasLC = hasLCColumns;

        if (hasLCColumns && cols.size() >= 8) {
            rec.inductance = cols[5].toDouble();
            rec.capacitance = cols[6].toDouble();
        }

        int specCount = cols.size() - spectrumStartCol;
        rec.spectrumPoints.reserve(specCount);

        double fallbackStep = (specCount > 1) ? (1100.0 - 350.0) / (specCount - 1) : 1.0;
        for (int i = spectrumStartCol; i < cols.size(); ++i) {
            int idx = i - spectrumStartCol;
            double wl = (idx < headerWavelengths.size())
                            ? headerWavelengths[idx]
                            : (350.0 + idx * fallbackStep);
            rec.spectrumPoints.append(QPointF(wl, cols[i].toDouble()));
        }

        rec.label = QString("%1 | #%2 (%3 s)")
                        .arg(baseName)
                        .arg(rec.nr)
                        .arg(rec.timeSec, 0, 'f', 2);

        rec.color = nextDefaultColor();

        auto *rowItem = new QTreeWidgetItem(fileItem);
        rowItem->setText(0, QString("#%1  (%2 s)  |  U=%3, X=%4")
                                .arg(rec.nr)
                                .arg(rec.timeSec, 0, 'f', 2)
                                .arg(rec.voltage, 0, 'f', 1)
                                .arg(rec.reactance, 0, 'f', 1));
        rowItem->setToolTip(0, rec.label);
        rowItem->setFlags(rowItem->flags() | Qt::ItemIsUserCheckable);
        rowItem->setCheckState(0, Qt::Unchecked);

        auto *btnColor = new QPushButton();
        btnColor->setFixedSize(42, 20);
        btnColor->setCursor(Qt::PointingHandCursor);
        btnColor->setToolTip("Zmień kolor wykresu (RGB)");
        btnColor->setStyleSheet(QString("background-color: %1; border: 1px solid #666; border-radius: 3px;")
                                    .arg(rec.color.name()));

        ui->treeWidget_files->setItemWidget(rowItem, 1, btnColor);
        rec.colorButton = btnColor;

        recordsMap.insert(rowItem, rec);

        connect(btnColor, &QPushButton::clicked, this, [this, rowItem]() {
            if (!recordsMap.contains(rowItem)) return;
            MeasurementRecord &r = recordsMap[rowItem];

            QColor chosen = QColorDialog::getColor(r.color, this, "Wybierz kolor widma (RGB)");
            if (!chosen.isValid()) return;

            r.color = chosen;
            r.colorButton->setStyleSheet(QString("background-color: %1; border: 1px solid #666; border-radius: 3px;")
                                             .arg(chosen.name()));

            if (r.activeSeries) {
                QPen pen = r.activeSeries->pen();
                pen.setColor(chosen);
                r.activeSeries->setPen(pen);
            }
        });

        loadedCount++;
    }
    file.close();

    ui->treeWidget_files->blockSignals(false);

    if (loadedCount == 0) {
        delete fileItem;
        QMessageBox::information(this, "Brak danych", "Nie znaleziono poprawnych wierszy pomiarowych w pliku CSV.");
        return;
    }

    fileItem->setExpanded(true);
}

void ChartComparator::onTreeItemChanged(QTreeWidgetItem *item, int column)
{
    if (column != 0 || !recordsMap.contains(item)) return;

    MeasurementRecord &rec = recordsMap[item];

    if (item->checkState(0) == Qt::Checked) {
        if (!rec.activeSeries) {
            rec.activeSeries = new QLineSeries(chartSpectrum);
            rec.activeSeries->setName(rec.label);

            QPen pen(rec.color);
            pen.setWidth(2);
            rec.activeSeries->setPen(pen);
            rec.activeSeries->replace(rec.spectrumPoints);

            chartSpectrum->addSeries(rec.activeSeries);
            rec.activeSeries->attachAxis(axisX);
            rec.activeSeries->attachAxis(axisY);

            connect(rec.activeSeries, &QLineSeries::clicked, this, [this, item](const QPointF &) {
                ui->treeWidget_files->setCurrentItem(item);
                selectAndHighlightRecord(item);
            });

            updateChartAxes();
            selectAndHighlightRecord(item);
        }
    } else {
        if (rec.activeSeries) {
            chartSpectrum->removeSeries(rec.activeSeries);
            delete rec.activeSeries;
            rec.activeSeries = nullptr;

            if (highlightedItem == item) {
                highlightedItem = nullptr;
            }
            updateChartAxes();
        }
    }
}

void ChartComparator::onTreeCurrentItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *)
{
    if (current && recordsMap.contains(current)) {
        selectAndHighlightRecord(current);
    }
}

void ChartComparator::selectAndHighlightRecord(QTreeWidgetItem *item)
{
    if (highlightedItem && recordsMap.contains(highlightedItem)) {
        MeasurementRecord &prev = recordsMap[highlightedItem];
        if (prev.activeSeries) {
            QPen pen = prev.activeSeries->pen();
            pen.setWidth(2);
            prev.activeSeries->setPen(pen);
        }
    }

    highlightedItem = item;
    MeasurementRecord &curr = recordsMap[item];

    if (curr.activeSeries) {
        QPen pen = curr.activeSeries->pen();
        pen.setWidth(4);
        curr.activeSeries->setPen(pen);
    }

    updateDetailsPanel(curr);
}

void ChartComparator::updateDetailsPanel(const MeasurementRecord &rec)
{
    ui->label_selectedName->setText(QString("Pomiar: %1").arg(rec.label));
    ui->label_selectedName->setStyleSheet(QString("color: %1; font-weight: bold;").arg(rec.color.name()));

    ui->label_nr->setText(QString("Nr próbki: %1").arg(rec.nr));
    ui->label_time->setText(QString("Czas: %1 s").arg(rec.timeSec, 0, 'f', 3));
    ui->label_voltage->setText(QString("Napięcie (U): %1").arg(rec.voltage, 0, 'f', 3));
    ui->label_current->setText(QString("Prąd (I): %1").arg(rec.current, 0, 'f', 4));
    ui->label_reactance->setText(QString("Reaktancja (X): %1 Ω").arg(rec.reactance, 0, 'f', 3));

    if (rec.hasLC) {
        ui->label_inductance->setText(QString("Indukcyjność (L): %1").arg(rec.inductance, 0, 'g', 5));
        ui->label_capacitance->setText(QString("Pojemność (C): %1").arg(rec.capacitance, 0, 'g', 5));
    } else {
        ui->label_inductance->setText("Indukcyjność (L): brak w CSV");
        ui->label_capacitance->setText("Pojemność (C): brak w CSV");
    }
}

void ChartComparator::clearDetailsPanel()
{
    ui->label_selectedName->setText("Wybrany pomiar: brak");
    ui->label_selectedName->setStyleSheet("");
    ui->label_nr->setText("Nr próbki: —");
    ui->label_time->setText("Czas: —");
    ui->label_voltage->setText("Napięcie (U): —");
    ui->label_current->setText("Prąd (I): —");
    ui->label_reactance->setText("Reaktancja (X): —");
    ui->label_inductance->setText("Indukcyjność (L): —");
    ui->label_capacitance->setText("Pojemność (C): —");
}

void ChartComparator::updateChartAxes()
{
    const auto allSeries = chartSpectrum->series();
    if (allSeries.isEmpty()) return;

    bool first = true;
    double minX = 0, maxX = 0, minY = 0, maxY = 0;

    for (QAbstractSeries *s : allSeries) {
        auto *line = qobject_cast<QLineSeries*>(s);
        if (!line) continue;

        for (const QPointF &pt : line->points()) {
            if (first) {
                minX = maxX = pt.x();
                minY = maxY = pt.y();
                first = false;
            } else {
                minX = std::min(minX, pt.x());
                maxX = std::max(maxX, pt.x());
                minY = std::min(minY, pt.y());
                maxY = std::max(maxY, pt.y());
            }
        }
    }

    if (!first) {
        double padY = (maxY - minY) * 0.05;
        if (padY == 0) padY = 10.0;

        axisX->setRange(minX, maxX);
        axisY->setRange(std::max(0.0, minY - padY), maxY + padY);
    }
}

QColor ChartComparator::nextDefaultColor()
{
    static const QVector<QColor> palette = {
        QColor(0, 210, 255),   // Cyjan
        QColor(255, 99, 132),  // Koralowy
        QColor(46, 204, 113),  // Zielony
        QColor(241, 196, 15),  // Żółty
        QColor(155, 89, 182),  // Fioletowy
        QColor(230, 126, 34),  // Pomarańczowy
        QColor(26, 188, 156),  // Turkusowy
        QColor(236, 240, 241)  // Jasnoszary
    };
    return palette[colorIndex++ % palette.size()];
}