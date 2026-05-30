#include "data/SecondaryCSVParser.h"
#include <QDebug>

// ─────────────────────────────────────────────────────────────────────────────

bool SecondaryCSVParser::isYearColumn(const QString& h) const
{
    bool ok = false;
    int year = h.toInt(&ok);
    return ok && year >= 1900 && year <= 2099;
}

bool SecondaryCSVParser::isValidValue(const QString& val) const
{
    QString v = val.trimmed();
    if (v.isEmpty()) return false;
    if (v == "-" || v == "^" || v == "♦" || v == "n/a" || v == "N/A") return false;
    // Reject pure percentage/growth strings like "0.3%" or "0.3%,2.2%"
    if (v.contains('%')) return false;
    // Must be parseable as double
    bool ok = false;
    v.toDouble(&ok);
    return ok;
}

// ─────────────────────────────────────────────────────────────────────────────

DataRows SecondaryCSVParser::parse(const QByteArray& data, const QString& metricKey) const
{
    DataRows result;

    QString text = QString::fromUtf8(data);
    // Strip BOM
    if (text.startsWith(QChar(0xFEFF))) text = text.mid(1);

    QStringList lines = text.split('\n', Qt::KeepEmptyParts);
    if (lines.size() < 3) return result;

    // ── Header row: col 0 = unit label, col 1+ = years ───────────────────────
    QString headerLine = lines[0];
    headerLine.remove('\r');
    QStringList headers = splitLine(headerLine);

    // Build index → year map (only numeric year columns, first occurrence wins)
    QMap<int, int> colToYear;
    QSet<int> seenYears;
    for (int j = 1; j < headers.size(); ++j) {
        QString h = headers[j].trimmed();
        if (isYearColumn(h)) {
            int yr = h.toInt();
            if (!seenYears.contains(yr)) {   // skip duplicate year columns
                seenYears.insert(yr);
                colToYear[j] = yr;
            }
        }
    }

    if (colToYear.isEmpty()) {
        qWarning() << "SecondaryCSVParser: no year columns found in header";
        return result;
    }

    // ── Data rows (skip empty / spacer rows) ──────────────────────────────────
    for (int i = 1; i < lines.size(); ++i)
    {
        QString line = lines[i];
        line.remove('\r');
        line = line.trimmed();
        if (line.isEmpty()) continue;

        QStringList cols = splitLine(line);
        if (cols.isEmpty()) continue;

        QString country = cols[0].trimmed();
        // Skip blank country names or aggregate totals we want to keep
        if (country.isEmpty()) continue;

        for (auto it = colToYear.begin(); it != colToYear.end(); ++it)
        {
            int colIdx = it.key();
            int year   = it.value();

            if (colIdx >= cols.size()) continue;
            QString rawVal = cols[colIdx].trimmed();
            if (!isValidValue(rawVal)) continue;

            DataRow row;
            row["entity"]    = country;
            row["year"]      = QString::number(year);
            row[metricKey]   = rawVal;
            result.append(row);
        }
    }

    qDebug() << "SecondaryCSVParser: parsed" << result.size()
             << "rows for metric" << metricKey;
    return result;
}

QStringList SecondaryCSVParser::parseCountries(const QByteArray& data) const
{
    QStringList countries;

    QString text = QString::fromUtf8(data);
    if (text.startsWith(QChar(0xFEFF))) text = text.mid(1);

    QStringList lines = text.split('\n', Qt::KeepEmptyParts);
    for (int i = 1; i < lines.size(); ++i) {
        QString line = lines[i];
        line.remove('\r');
        line = line.trimmed();
        if (line.isEmpty()) continue;

        QString first = splitLine(line).value(0).trimmed();
        if (!first.isEmpty())
            countries.append(first);
    }

    return countries;
}

QStringList SecondaryCSVParser::splitLine(const QString& line) const
{
    QStringList result;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.length(); ++i) {
        QChar c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.length() && line[i+1] == '"') {
                current += '"'; ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            result.append(current);
            current.clear();
        } else {
            current += c;
        }
    }
    result.append(current);
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseMerged: combine two wide CSVs into a single DataRows keyed by
// (entity, year). Rows from file1 carry key1, rows from file2 carry key2.
// If a (entity,year) pair appears in both, they are merged into one DataRow.
// ─────────────────────────────────────────────────────────────────────────────
DataRows SecondaryCSVParser::parseMerged(const QByteArray& data1, const QString& key1,
                                          const QByteArray& data2, const QString& key2) const
{
    DataRows rows1 = parse(data1, key1);
    DataRows rows2 = parse(data2, key2);

    // Build a map from (entity|year) → index in merged result
    QMap<QString, int> idx;
    DataRows merged;
    merged.reserve(rows1.size() + rows2.size());

    auto addRows = [&](const DataRows& rows) {
        for (const DataRow& row : rows) {
            QString key = row.value("entity") + "|" + row.value("year");
            if (idx.contains(key)) {
                // Merge: copy additional metric key into existing row
                for (auto it = row.begin(); it != row.end(); ++it) {
                    if (it.key() != "entity" && it.key() != "year")
                        merged[idx[key]][it.key()] = it.value();
                }
            } else {
                idx[key] = merged.size();
                merged.append(row);
            }
        }
    };

    addRows(rows1);
    addRows(rows2);

    qDebug() << "SecondaryCSVParser::parseMerged:" << merged.size()
             << "merged rows (" << key1 << "+" << key2 << ")";
    return merged;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseFuelYearHeader: extract fuel name and year from "Oil(2023)" style header
// ─────────────────────────────────────────────────────────────────────────────
bool SecondaryCSVParser::parseFuelYearHeader(const QString& h, QString& fuel, int& year) const
{
    // Match pattern: "SomeName(YYYY)"
    int open  = h.lastIndexOf('(');
    int close = h.lastIndexOf(')');
    if (open < 0 || close < 0 || close <= open) return false;

    QString yearStr = h.mid(open + 1, close - open - 1).trimmed();
    bool ok = false;
    year = yearStr.toInt(&ok);
    if (!ok || year < 1900 || year > 2099) return false;

    fuel = h.left(open).trimmed();
    // Normalize: remove special chars, lowercase for key
    fuel.replace("- ", "").replace("#", "").replace("  ", " ");
    return !fuel.isEmpty();
}

// ─────────────────────────────────────────────────────────────────────────────
// parseFuelYear: for files like electricity_mix_srwe.csv and energy_by_type.csv
// Headers: "Oil(2023)", "Gas(2023)", ..., "Oil(2024)", "Gas(2024)", ...
// We pick the LATEST year available and output one row per country with all fuels.
// fuelKeyMap: normalized fuel name → metric key (e.g. "Oil" → "oil_twh")
// ─────────────────────────────────────────────────────────────────────────────
DataRows SecondaryCSVParser::parseFuelYear(const QByteArray& data,
                                            const QMap<QString,QString>& fuelKeyMap) const
{
    DataRows result;

    QString text = QString::fromUtf8(data);
    if (text.startsWith(QChar(0xFEFF))) text = text.mid(1);

    QStringList lines = text.split('\n', Qt::KeepEmptyParts);
    if (lines.size() < 2) return result;

    QString headerLine = lines[0]; headerLine.remove('\r');
    QStringList headers = splitLine(headerLine);

    // Find the latest year in the headers
    int latestYear = 0;
    for (int j = 1; j < headers.size(); ++j) {
        QString fuel; int year;
        if (parseFuelYearHeader(headers[j].trimmed(), fuel, year))
            latestYear = qMax(latestYear, year);
    }
    if (latestYear == 0) return result;

    // Build col index → metric key for the latest year only
    QMap<int, QString> colToKey;
    for (int j = 1; j < headers.size(); ++j) {
        QString fuel; int year;
        if (!parseFuelYearHeader(headers[j].trimmed(), fuel, year)) continue;
        if (year != latestYear) continue;
        // Find matching key (case-insensitive prefix match)
        for (auto it = fuelKeyMap.begin(); it != fuelKeyMap.end(); ++it) {
            if (fuel.toLower().startsWith(it.key().toLower()) ||
                it.key().toLower().startsWith(fuel.toLower().left(4))) {
                colToKey[j] = it.value();
                break;
            }
        }
    }

    if (colToKey.isEmpty()) {
        qWarning() << "parseFuelYear: no matching columns for year" << latestYear;
        return result;
    }

    // Parse data rows
    for (int i = 1; i < lines.size(); ++i) {
        QString line = lines[i]; line.remove('\r'); line = line.trimmed();
        if (line.isEmpty()) continue;

        QStringList cols = splitLine(line);
        if (cols.isEmpty()) continue;

        QString country = cols[0].trimmed();
        if (country.isEmpty()) continue;

        DataRow row;
        row["entity"] = country;
        row["year"]   = QString::number(latestYear);

        bool hasAny = false;
        for (auto it = colToKey.begin(); it != colToKey.end(); ++it) {
            int colIdx = it.key();
            if (colIdx >= cols.size()) continue;
            QString rawVal = cols[colIdx].trimmed();
            if (!isValidValue(rawVal)) continue;
            row[it.value()] = rawVal;
            hasAny = true;
        }

        if (hasAny) result.append(row);
    }

    qDebug() << "SecondaryCSVParser::parseFuelYear: year=" << latestYear
             << "rows=" << result.size();
    return result;
}
