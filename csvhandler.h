#ifndef CSVHANDLER_H
#define CSVHANDLER_H

#include <QFile>
#include <QTextStream>
#include <QString>
#include <QList>
#include <QPointF>

class csvHandler
{
public:
    explicit csvHandler(const QString &filePath = "pomiary.csv");
    ~csvHandler();

    bool startNewFile(const QString &filePath);
    bool addRow(int nr, qint64 timeMs, double voltage, double current, double reactance, const QList<QPointF> &spectrum);
    void closeFile();

private:
    QFile file;
    QTextStream out;
};

#endif // CSVHANDLER_H
