#include "csvhandler.h"

csvHandler::csvHandler(const QString &filePath)
{
    file.setFileName(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        out.setDevice(&file);
    }
}
csvHandler::~csvHandler()
{
    closeFile();
}

bool csvHandler::startNewFile(const QString &filePath)
{
    closeFile();
    file.setFileName(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        out.setDevice(&file);
        return true;
    }
    return false;
}

bool csvHandler::addRow(int nr, qint64 timeMs, double voltage, double current, double reactance, const QList<QPointF> &spectrum)
{
    if (!file.isOpen() || spectrum.isEmpty()) return false;

    out << nr << ";"
        << timeMs << ";"
        << voltage << ";"
        << current << ";"
        << reactance;

    for (const QPointF &pt : spectrum) {
        if (pt.x() >= 350.0) {
            out << ";" << pt.y();
        }
    }

    out << "\n";
    out.flush();
    return true;
}

void csvHandler::closeFile()
{
    if (file.isOpen()) {
        out.flush();
        file.close();
    }
}
