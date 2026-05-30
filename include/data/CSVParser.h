#pragma once

#include "data/DataModels.h"
#include <QByteArray>

class CSVParser
{
public:
    CSVParser() = default;

    // Parses raw CSV bytes into a list of key→value maps.
    // First row is treated as the header.
    DataRows parse(const QByteArray& data) const;

private:
    QStringList splitLine(const QString& line) const;
};
