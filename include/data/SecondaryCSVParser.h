#pragma once

#include "data/DataModels.h"
#include <QByteArray>
#include <QString>
#include <QStringList>

// ─────────────────────────────────────────────────────────────────────────────
// SecondaryCSVParser
//
// Parses the BP/SRWE "wide" CSV format used by secondary datasets:
//
//   Row 0:  header — col 0 = unit label, col 1+ = year numbers
//   Row 1:  empty spacer row (skipped)
//   Row 2+: country row — col 0 = country name, col 1+ = values per year
//
// The parser pivots this into the same long-format DataRows used by the rest
// of the app:
//   { "entity": "Canada", "year": "2000", "<metric>": "10.5", ... }
//
// Special values "-", "^", "♦", and empty strings are treated as NaN (omitted).
// Trailing summary columns like "2014-24", "%", "Growth" are also skipped.
// ─────────────────────────────────────────────────────────────────────────────
class SecondaryCSVParser
{
public:
    // Parse standard wide CSV (country rows, year columns)
    DataRows parse(const QByteArray& data, const QString& metricKey) const;

    // Merge two wide CSVs into one DataRows joined by (entity, year)
    DataRows parseMerged(const QByteArray& data1, const QString& key1,
                         const QByteArray& data2, const QString& key2) const;

    // Parse fuel×year pivot format: headers are "Oil(2023)", "Gas(2024)" etc.
    // Returns long-format rows: {entity, year, oil_twh, gas_twh, ...}
    // Only uses the latest year found in the file.
    DataRows parseFuelYear(const QByteArray& data,
                           const QMap<QString,QString>& fuelKeyMap) const;

    QStringList parseCountries(const QByteArray& data) const;

private:
    QStringList splitLine(const QString& line) const;
    bool isYearColumn(const QString& header) const;
    bool isValidValue(const QString& val) const;
    // Extract "Oil" and 2023 from "Oil(2023)"
    bool parseFuelYearHeader(const QString& h, QString& fuel, int& year) const;
};
