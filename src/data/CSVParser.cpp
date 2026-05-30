#include "data/CSVParser.h"
#include <QTextStream>
#include <QDebug>

DataRows CSVParser::parse(const QByteArray& data) const
{
    DataRows result;

    QString text = QString::fromUtf8(data);
    QStringList lines = text.split('\n', Qt::SkipEmptyParts);

    if (lines.size() < 2)
        return result;

    // Trim BOM and carriage returns from header line
    QString headerLine = lines[0];
    headerLine.remove('\r');
    headerLine = headerLine.trimmed();
    if (headerLine.startsWith(QChar(0xFEFF)))
        headerLine = headerLine.mid(1);

    QStringList rawHeaders = splitLine(headerLine);

    // CRITICAL: normalize ALL headers to lowercase so that
    // "Year" == "year", "Entity" == "entity", "Coal" == "coal", etc.
    // This is needed because OWID CSVs use title-case ("Year", "Entity")
    // but index.json keys are lowercase.
    QStringList headers;
    headers.reserve(rawHeaders.size());
    for (const QString& h : rawHeaders)
        headers.append(h.trimmed().toLower());

    qDebug() << "CSVParser: headers (normalized):" << headers;

    result.reserve(lines.size() - 1);

    for (int i = 1; i < lines.size(); ++i)
    {
        QString line = lines[i];
        line.remove('\r');
        line = line.trimmed();
        if (line.isEmpty())
            continue;

        QStringList values = splitLine(line);

        DataRow row;
        for (int j = 0; j < headers.size() && j < values.size(); ++j)
            row[headers[j]] = values[j].trimmed();

        result.append(row);
    }

    if (!result.isEmpty())
        qDebug() << "CSVParser: parsed" << result.size() << "rows, first row keys:" << result.first().keys();

    return result;
}

QStringList CSVParser::splitLine(const QString& line) const
{
    QStringList result;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.length(); ++i)
    {
        QChar c = line[i];

        if (c == '"')
        {
            // Handle escaped quotes ("") inside quoted fields
            if (inQuotes && i + 1 < line.length() && line[i + 1] == '"')
            {
                current += '"';
                ++i;
            }
            else
            {
                inQuotes = !inQuotes;
            }
        }
        else if (c == ',' && !inQuotes)
        {
            result.append(current);
            current.clear();
        }
        else
        {
            current += c;
        }
    }
    result.append(current);

    return result;
}
