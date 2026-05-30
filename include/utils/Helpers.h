#pragma once

#include "data/DataModels.h"
#include <QString>
#include <QColor>

namespace Helpers
{
    // Build a full dataset download URL.
    QString buildDatasetUrl(const QString& baseUrl, const QString& path);

    // Aggregate per-country rows into one row per year (global sum).
    // Call this before charting or KPI computation.
    DataRows aggregateByYear(const DataRows& rows, const Dataset& dataset);

    // Compute KPI summaries (automatically aggregates first).
    QList<KPISummary> computeKPIs(const DataRows& rows, const Dataset& dataset);

    // Format a large number with K/M/B suffix.
    QString formatNumber(double value);

    // Build an AI analysis prompt from dataset metadata + aggregated data.
    QString buildAnalysisPrompt(const Dataset& dataset, const DataRows& rows);

    // Palette of series colors (returns color at index % size).
    QColor seriesColor(int index);

    // Slightly lighter version of a color.
    QColor lighten(const QColor& c, int amount = 30);
}
