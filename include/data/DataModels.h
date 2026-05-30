#pragma once

#include <QString>
#include <QList>
#include <QMap>
#include <QStringList>
#include <QColor>

// ─── Dataset metadata loaded from index.json ────────────────────────────────

struct Dataset
{
    QString id;
    QString name;
    QString category;       // "primary" | "secondary"
    QString group;
    QString path;           // URL fragment for single-file datasets
    QString source;
    QString description;
    QString units;
    QString format;         // "long" | "wide" | "wide_merged" | "wide_fuel_year"
    QString metricKey;      // for wide-format single file
    QStringList metricKeys; // for wide_merged
    QMap<QString,QString> paths;       // for wide_merged
    QMap<QString,QString> fuelKeyMap;  // for wide_fuel_year: fuel name → metric key

    // Visualization hints
    QString defaultChart;
    QString xAxis;
    QString yAxis;
    bool    stacked = false;

    QMap<QString, QString> columns;

    int timeStart = 0;
    int timeEnd   = 0;

    bool isValid() const { return !id.isEmpty(); }
    bool isMerged() const { return format == "wide_merged"; }

    QStringList yKeys() const
    {
        static const QStringList skip = {
            "country", "entity", "region", "code", "iso_code"
        };
        QStringList keys;
        for (const QString& k : columns.keys())
        {
            if (k == xAxis) continue;
            if (skip.contains(k, Qt::CaseInsensitive)) continue;
            keys.append(k);
        }
        return keys;
    }
};

// ─── Parsed CSV ──────────────────────────────────────────────────────────────

using DataRow  = QMap<QString, QString>;
using DataRows = QList<DataRow>;

// ─── KPI card data ───────────────────────────────────────────────────────────

struct KPISummary
{
    QString label;
    QString value;
    QString unit;
    QString trend;       // "up" | "down" | "flat"
    QString changeStr;   // e.g. "+12.3%"
    QColor  accentColor;
};
