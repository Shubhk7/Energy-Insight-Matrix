#include "utils/Helpers.h"
#include <cmath>
#include <algorithm>
#include <QDebug>

namespace Helpers
{

QString buildDatasetUrl(const QString& baseUrl, const QString& path)
{
    if (baseUrl.endsWith('/'))
        return baseUrl + path;
    return baseUrl + '/' + path;
} 

QColor seriesColor(int index)
{
    static const QColor palette[] = {
        QColor("#4dabf7"),
        QColor("#51cf66"),
        QColor("#ff6b6b"),
        QColor("#ffd43b"),
        QColor("#845ef7"),
        QColor("#ffa94d"),
        QColor("#38d9a9"),
        QColor("#f783ac"),
        QColor("#a9e34b"),
        QColor("#74c0fc"),
    };
    constexpr int N = static_cast<int>(sizeof(palette) / sizeof(palette[0]));
    return palette[((index % N) + N) % N];
}

QColor lighten(const QColor& c, int amount)
{
    return QColor(
        qMin(255, c.red()   + amount),
        qMin(255, c.green() + amount),
        qMin(255, c.blue()  + amount)
    );
}

QString formatNumber(double value)
{
    if (std::abs(value) >= 1e9)
        return QString::number(value / 1e9, 'f', 2) + "B";
    if (std::abs(value) >= 1e6)
        return QString::number(value / 1e6, 'f', 2) + "M";
    if (std::abs(value) >= 1e3)
        return QString::number(value / 1e3, 'f', 1) + "K";
    return QString::number(value, 'f', 1);
}

// ─────────────────────────────────────────────────────────────────────────────
// resolveKey: find the actual key in a DataRow that matches the given name,
// case-insensitively. Since CSVParser now lowercases all headers this mostly
// returns the exact key, but we keep the fallback for safety.
// ─────────────────────────────────────────────────────────────────────────────
static QString resolveKey(const DataRow& row, const QString& want)
{
    // Exact match first (CSVParser already lowercased everything)
    if (row.contains(want))
        return want;

    // Case-insensitive fallback
    QString wantLower = want.toLower();
    for (const QString& k : row.keys())
        if (k.toLower() == wantLower)
            return k;

    return QString(); // not found
}

// ─────────────────────────────────────────────────────────────────────────────
// aggregateByYear
//
// The API CSVs have one row per (country/entity, year).
// We sum all numeric y-columns across all entities for each year so we get
// one clean row per year suitable for charting.
//
// Per-capita datasets (detected by units containing "per capita" or "per person")
// are averaged instead of summed.
// ─────────────────────────────────────────────────────────────────────────────

DataRows aggregateByYear(const DataRows& rows, const Dataset& dataset)
{
    if (rows.isEmpty()) return {};

    const DataRow& firstRow = rows.first();

    // Resolve the x-axis column (handles "year" -> "year" after lowercase normalization)
    QString xCol = resolveKey(firstRow, dataset.xAxis);
    if (xCol.isEmpty())
    {
        // Try common alternatives
        for (const QString& candidate : {"year", "date", "time", "period"})
        {
            xCol = resolveKey(firstRow, candidate);
            if (!xCol.isEmpty()) break;
        }
    }
    if (xCol.isEmpty())
    {
        qWarning() << "aggregateByYear: cannot find x-axis column" << dataset.xAxis
                   << "in row keys:" << firstRow.keys();
        return rows;
    }

    // Discover which y-keys from the dataset actually exist in the CSV
    QStringList yKeys;
    for (const QString& k : dataset.yKeys())
    {
        QString resolved = resolveKey(firstRow, k);
        if (!resolved.isEmpty())
            yKeys.append(resolved);
    }

    // Fallback 1: partial/contains match
    // e.g. index key "coal" matches CSV column "coal share of electricity (%)"
    if (yKeys.isEmpty())
    {
        qWarning() << "aggregateByYear: exact match failed for" << dataset.yKeys()
                   << ". Trying partial/contains match against:" << firstRow.keys();
        for (const QString& want : dataset.yKeys())
        {
            QString wl = want.toLower();
            for (const QString& col : firstRow.keys())
            {
                if (col.contains(wl, Qt::CaseInsensitive))
                {
                    if (!yKeys.contains(col))
                        yKeys.append(col);
                    break;
                }
            }
        }
    }

    // Fallback 2: auto-detect all numeric columns
    if (yKeys.isEmpty())
    {
        qWarning() << "aggregateByYear: partial match also failed. Auto-detecting numeric columns.";
        for (const QString& col : firstRow.keys())
        {
            if (col == xCol) continue;
            if (col == "country" || col == "entity" || col == "region" ||
                col == "iso_code" || col == "code")
                continue;
            bool ok;
            firstRow.value(col).toDouble(&ok);
            if (ok) yKeys.append(col);
        }
    }

    if (yKeys.isEmpty())
    {
        qWarning() << "aggregateByYear: still no y-keys. Returning raw rows.";
        return rows;
    }

    qDebug() << "aggregateByYear: xCol=" << xCol << "yKeys=" << yKeys;

    // Detect per-capita datasets: average instead of sum
    bool isPerCapita = dataset.units.contains("per capita", Qt::CaseInsensitive)
                    || dataset.units.contains("per person", Qt::CaseInsensitive)
                    || dataset.units.contains("kWh/person", Qt::CaseInsensitive);

    // Sum (and count) by year
    QMap<int, QMap<QString, double>> sums;
    QMap<int, int> counts; // for averaging

    for (const DataRow& row : rows)
    {
        bool okY;
        int year = row.value(xCol).toInt(&okY);
        if (!okY) continue;

        counts[year]++;
        for (const QString& key : yKeys)
        {
            bool okV;
            double v = row.value(key).toDouble(&okV);
            if (okV)
                sums[year][key] += v;
        }
    }

    QList<int> years = sums.keys();
    std::sort(years.begin(), years.end());

    DataRows result;
    result.reserve(years.size());

    for (int yr : years)
    {
        DataRow r;
        r[xCol] = QString::number(yr);
        for (const QString& key : yKeys)
        {
            double val = sums[yr].value(key, 0.0);
            if (isPerCapita && counts[yr] > 0)
                val /= counts[yr];
            r[key] = QString::number(val, 'f', 6);
        }
        result.append(r);
    }

    qDebug() << "aggregateByYear: produced" << result.size() << "year rows"
             << "(isPerCapita=" << isPerCapita << ")";
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────

QList<KPISummary> computeKPIs(const DataRows& rows, const Dataset& dataset)
{
    QList<KPISummary> result;
    if (rows.isEmpty()) return result;

    DataRows agg = aggregateByYear(rows, dataset);
    if (agg.isEmpty()) return result;

    const DataRow& firstAgg = agg.first();

    // xCol in the aggregated data (already resolved)
    QString xCol = resolveKey(firstAgg, dataset.xAxis);
    if (xCol.isEmpty()) xCol = "year";

    // Collect y-keys from the aggregated data (everything except the x-axis)
    QStringList yKeys;
    for (const QString& k : firstAgg.keys())
    {
        if (k == xCol) continue;
        yKeys.append(k);
    }

    for (int ci = 0; ci < yKeys.size() && ci < 4; ++ci)
    {
        const QString& key = yKeys[ci];

        QList<QPair<int, double>> series;
        for (const DataRow& row : agg)
        {
            bool okX, okY;
            int    yr  = row.value(xCol).toInt(&okX);
            double val = row.value(key).toDouble(&okY);
            if (okX && okY)
                series.append({ yr, val });
        }
        if (series.size() < 2) continue;

        std::sort(series.begin(), series.end(),
                  [](const auto& a, const auto& b){ return a.first < b.first; });

        double latest = series.last().second;

        // Find value 5 years before latest
        int    targetYear = series.last().first - 5;
        double prior = series.first().second;
        for (const auto& p : series)
            if (p.first <= targetYear) prior = p.second;

        double changePct = (prior != 0.0 && std::abs(prior) > 1e-9)
            ? ((latest - prior) / std::abs(prior)) * 100.0
            : 0.0;

        KPISummary kpi;
        // Use the human-readable label from dataset.columns if available,
        // otherwise fall back to the key itself
        kpi.label      = dataset.columns.value(key, dataset.columns.value(key.toLower(), key));
        kpi.value      = formatNumber(latest);
        kpi.unit       = dataset.units;
        kpi.trend      = (changePct > 0.5) ? "up" : (changePct < -0.5) ? "down" : "flat";
        kpi.changeStr  = (changePct >= 0 ? "+" : "") + QString::number(changePct, 'f', 1) + "%";
        kpi.accentColor = seriesColor(ci);
        result.append(kpi);
    }

    qDebug() << "computeKPIs: produced" << result.size() << "KPIs";
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────

QString buildAnalysisPrompt(const Dataset& dataset, const DataRows& rows)
{
    DataRows agg = aggregateByYear(rows, dataset);

    QString prompt;
    prompt += "You are an expert energy analyst. Analyse this global energy dataset "
              "and provide 4 concise data-driven insights with specific numbers. "
              "Focus on key trends, growth rates, and policy implications.\n\n";
    prompt += "Dataset: "     + dataset.name        + "\n";
    prompt += "Units: "       + dataset.units       + "\n";
    prompt += "Time range: "  + QString::number(dataset.timeStart)
              + " - "         + QString::number(dataset.timeEnd) + "\n\n";

    QStringList keys;
    if (!agg.isEmpty())
        keys = agg.first().keys();

    prompt += keys.join(", ") + "\n";

    int startRow = qMax(0, agg.size() - 10);
    for (int i = startRow; i < agg.size(); ++i)
    {
        QStringList vals;
        for (const QString& k : keys)
            vals.append(agg[i].value(k, "0"));
        prompt += vals.join(", ") + "\n";
    }

    prompt += "\nRespond with exactly 4 numbered points. No markdown. Plain text only.";
    return prompt;
}

} // namespace Helpers
