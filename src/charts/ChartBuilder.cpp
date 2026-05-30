#include "charts/ChartBuilder.h"
#include "ui/HoverChartView.h"
#include "utils/Helpers.h"
#include <QPainter>
#include <QtCharts/QLineSeries>
#include <QtCharts/QAreaSeries>
#include <QtCharts/QStackedBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarCategoryAxis>
#include <QDebug>
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
// ORDERING RULE:
//   1. new QChart()
//   2. applyBaseStyle()   ← sets theme + colors (must precede addSeries)
//   3. Add axes
//   4. Add series + attachAxis
//   5. styleAxes()        ← override axis colors after Qt theme resets them
//
// NEVER call setTheme() after addSeries — it resets every series pen/color.
// ─────────────────────────────────────────────────────────────────────────────

// Case-insensitive key lookup in a DataRow
static QString resolveKey(const DataRow& row, const QString& want)
{
    if (row.contains(want)) return want;
    QString wl = want.toLower();
    for (const QString& k : row.keys())
        if (k.toLower() == wl) return k;
    return {};
}

static void applyBaseStyle(QChart* chart, bool dark)
{
    // 1. Theme FIRST — must be before any series/axes
    chart->setTheme(dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);

    // 2. Solid background
    chart->setBackgroundBrush(QBrush(dark ? QColor("#1a2030") : QColor("#ffffff")));
    chart->setBackgroundPen(QPen(dark ? QColor("#252e44") : QColor("#e2e8f0"), 1));
    chart->setBackgroundVisible(true);
    chart->setBackgroundRoundness(8.0);
    chart->setDropShadowEnabled(false);

    // 3. Title
    QFont titleFont;
    titleFont.setPointSize(9);
    titleFont.setBold(true);
    chart->setTitleFont(titleFont);
    chart->setTitleBrush(QBrush(dark ? QColor("#c8d0e0") : QColor("#1e293b")));

    // 4. Legend
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    QFont legFont;
    legFont.setPointSize(8);
    chart->legend()->setFont(legFont);
    chart->legend()->setColor(dark ? QColor("#1a2030") : QColor("#ffffff"));
    chart->legend()->setLabelColor(dark ? QColor("#94a3b8") : QColor("#334155"));
    chart->legend()->setBorderColor(dark ? QColor("#252e44") : QColor("#e2e8f0"));

    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->setAnimationDuration(500);
}

static void styleAxes(QChart* chart, bool dark)
{
    for (QAbstractAxis* ax : chart->axes())
    {
        QFont axTitleFont; axTitleFont.setPointSize(8);
        ax->setTitleFont(axTitleFont);
        QFont axLabelFont; axLabelFont.setPointSize(7);
        ax->setLabelsFont(axLabelFont);

        if (dark)
        {
            ax->setLabelsColor(QColor("#64748b"));
            ax->setTitleBrush(QBrush(QColor("#475569")));
            ax->setGridLinePen(QPen(QColor(255, 255, 255, 15)));
            ax->setLinePen(QPen(QColor(255, 255, 255, 25)));
        }
        else
        {
            ax->setLabelsColor(QColor("#475569"));
            ax->setTitleBrush(QBrush(QColor("#64748b")));
            ax->setGridLinePen(QPen(QColor(0, 0, 0, 15)));
            ax->setLinePen(QPen(QColor(0, 0, 0, 30)));
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────

void ChartBuilder::setDark(bool dark)
{
    m_dark = dark;
}

void ChartBuilder::applyTheme(QChartView* view, bool dark)
{
    // NOTE: We intentionally do NOT call setTheme() here because it resets
    // all series pens/colors on an already-populated chart.
    // We only repaint background, title, legend, and axis colors.
    if (!view || !view->chart()) return;
    m_dark = dark;
    QChart* chart = view->chart();

    chart->setBackgroundBrush(QBrush(dark ? QColor("#1a2030") : QColor("#ffffff")));
    chart->setBackgroundPen(QPen(dark ? QColor("#252e44") : QColor("#e2e8f0"), 1));
    chart->setTitleBrush(QBrush(dark ? QColor("#c8d0e0") : QColor("#1e293b")));
    chart->legend()->setColor(dark ? QColor("#1a2030") : QColor("#ffffff"));
    chart->legend()->setLabelColor(dark ? QColor("#94a3b8") : QColor("#334155"));
    chart->legend()->setBorderColor(dark ? QColor("#252e44") : QColor("#e2e8f0"));

    styleAxes(chart, dark);
    chart->update();
}

// ─────────────────────────────────────────────────────────────────────────────
// Master factory
// ─────────────────────────────────────────────────────────────────────────────

HoverChartView* ChartBuilder::createChart(const DataRows& rawData,
                                      const Dataset&  dataset,
                                      const QString&  titleOverride,
                                      const QString&  typeOverride)
{
    // ── Snapshot/fuel-year format: country rows, one year, multiple fuel cols ──
    // These must NOT be aggregated by year — they're already one row per country.
    // Always render as a grouped bar chart regardless of typeOverride.
    if (dataset.format == "wide_fuel_year")
    {
        if (rawData.isEmpty())
        {
            QChart* chart = new QChart();
            applyBaseStyle(chart, m_dark);
            chart->setTitle(titleOverride.isEmpty() ? dataset.name : titleOverride);
            HoverChartView* v = new HoverChartView(chart);
            v->setRenderHint(QPainter::Antialiasing);
            v->rebuildPointCache();
            return v;
        }
        return createGroupedBarChart(rawData, dataset, titleOverride);
    }

    // ── All other formats: aggregate to one row per year then chart ──────────
    DataRows data = Helpers::aggregateByYear(rawData, dataset);

    if (data.isEmpty())
    {
        QChart* chart = new QChart();
        applyBaseStyle(chart, m_dark);
        chart->setTitle(titleOverride.isEmpty() ? dataset.name : titleOverride);
        HoverChartView* v = new HoverChartView(chart);
        v->setRenderHint(QPainter::Antialiasing);
        v->rebuildPointCache();
        return v;
    }

    QString type = typeOverride.isEmpty() ? dataset.defaultChart : typeOverride;

    if (type == "area" || type == "stacked_area")
        return createStackedAreaChart(data, dataset, titleOverride);
    if (type == "bar" || type == "stacked_bar")
        return createStackedBarChart(data, dataset, titleOverride);

    return createLineChart(data, dataset, titleOverride);
}

// ─────────────────────────────────────────────────────────────────────────────
// Line chart
// ─────────────────────────────────────────────────────────────────────────────

HoverChartView* ChartBuilder::createLineChart(const DataRows& data,
                                          const Dataset&  dataset,
                                          const QString&  title)
{
    QChart* chart = new QChart();
    applyBaseStyle(chart, m_dark);  // FIRST
    chart->setTitle(title.isEmpty() ? dataset.name : title);

    QValueAxis* axisX = new QValueAxis();
    QValueAxis* axisY = new QValueAxis();
    axisX->setTitleText(dataset.xAxis);
    axisY->setTitleText(dataset.units);
    axisX->setLabelFormat("%d");
    axisX->setTickCount(6);
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    // Resolve xAxis key in the actual data (already lowercase after CSVParser fix)
    QString xCol = data.isEmpty() ? dataset.xAxis
                                  : resolveKey(data.first(), dataset.xAxis);
    if (xCol.isEmpty()) xCol = dataset.xAxis;

    // Resolve y-keys
    QStringList rawYKeys = dataset.yKeys();
    QStringList yKeys;
    if (!data.isEmpty())
    {
        for (const QString& k : rawYKeys)
        {
            QString r = resolveKey(data.first(), k);
            if (!r.isEmpty()) yKeys.append(r);
        }
    }
    if (yKeys.isEmpty()) yKeys = rawYKeys;

    double minX = 1e18, maxX = -1e18, maxY = -1e18;
    bool hasData = false;

    for (int ci = 0; ci < yKeys.size(); ++ci)
    {
        const QString& key = yKeys[ci];
        QLineSeries* series = new QLineSeries();
        // Label: check both original and lowercase keys
        QString label = dataset.columns.value(key, dataset.columns.value(key.toLower(), key));
        series->setName(label);

        QColor col = Helpers::seriesColor(ci);
        QPen pen(col);
        pen.setWidth(2);
        series->setPen(pen);
        series->setColor(col);

        for (const DataRow& row : data)
        {
            bool okX, okY;
            double x = row.value(xCol).toDouble(&okX);
            double y = row.value(key).toDouble(&okY);
            if (okX && okY && y > 0)
            {
                series->append(x, y);
                minX = qMin(minX, x);
                maxX = qMax(maxX, x);
                maxY = qMax(maxY, y);
                hasData = true;
            }
        }

        if (series->count() > 0)
        {
            chart->addSeries(series);
            series->attachAxis(axisX);
            series->attachAxis(axisY);
        }
        else
        {
            delete series;
        }
    }

    if (hasData && minX < maxX)
    {
        axisX->setRange(minX, maxX);
        axisY->setRange(0.0, maxY * 1.08);
    }

    styleAxes(chart, m_dark);

    HoverChartView* view = new HoverChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->rebuildPointCache();
    return view;
}

// ─────────────────────────────────────────────────────────────────────────────
// Stacked area chart
// ─────────────────────────────────────────────────────────────────────────────

HoverChartView* ChartBuilder::createStackedAreaChart(const DataRows& data,
                                                  const Dataset&  dataset,
                                                  const QString&  title)
{
    QChart* chart = new QChart();
    applyBaseStyle(chart, m_dark);
    chart->setTitle(title.isEmpty() ? dataset.name : title);

    QValueAxis* axisX = new QValueAxis();
    QValueAxis* axisY = new QValueAxis();
    axisX->setTitleText(dataset.xAxis);
    axisY->setTitleText(dataset.units);
    axisX->setLabelFormat("%d");
    axisX->setTickCount(6);
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    // Resolve keys
    QString xCol = data.isEmpty() ? dataset.xAxis : resolveKey(data.first(), dataset.xAxis);
    if (xCol.isEmpty()) xCol = dataset.xAxis;

    QStringList rawYKeys = dataset.yKeys();
    QStringList yKeys;
    if (!data.isEmpty())
    {
        for (const QString& k : rawYKeys)
        {
            QString r = resolveKey(data.first(), k);
            if (!r.isEmpty()) yKeys.append(r);
        }
    }
    if (yKeys.isEmpty()) yKeys = rawYKeys;

    // Collect sorted unique X values
    QList<double> xVals;
    for (const DataRow& row : data)
    {
        bool ok;
        double x = row.value(xCol).toDouble(&ok);
        if (ok) xVals.append(x);
    }
    std::sort(xVals.begin(), xVals.end());
    xVals.erase(std::unique(xVals.begin(), xVals.end()), xVals.end());

    if (xVals.isEmpty())
    {
        styleAxes(chart, m_dark);
        HoverChartView* v = new HoverChartView(chart);
        v->setRenderHint(QPainter::Antialiasing);
        v->rebuildPointCache();
        return v;
    }

    // Build x → DataRow lookup
    QMap<double, DataRow> rowMap;
    for (const DataRow& row : data)
    {
        bool ok;
        double x = row.value(xCol).toDouble(&ok);
        if (ok) rowMap[x] = row;
    }

    double maxY = 0.0;
    QVector<double> cumulative(xVals.size(), 0.0);

    for (int ci = 0; ci < yKeys.size(); ++ci)
    {
        const QString& key = yKeys[ci];

        QLineSeries* lower = new QLineSeries();
        QLineSeries* upper = new QLineSeries();

        for (int xi = 0; xi < xVals.size(); ++xi)
        {
            double x    = xVals[xi];
            double base = cumulative[xi];

            lower->append(x, base);

            bool okY;
            double y = rowMap.value(x).value(key).toDouble(&okY);
            if (!okY || y < 0) y = 0.0;

            double top = base + y;
            upper->append(x, top);
            cumulative[xi] = top;
            maxY = qMax(maxY, top);
        }

        QAreaSeries* area = new QAreaSeries(upper, lower);
        QString label = dataset.columns.value(key, dataset.columns.value(key.toLower(), key));
        area->setName(label);

        QColor col = Helpers::seriesColor(ci);
        QColor fill = col;
        fill.setAlphaF(0.65);
        area->setColor(fill);
        area->setBorderColor(col);
        QPen pen(col); pen.setWidth(1);
        area->setPen(pen);

        chart->addSeries(area);
        area->attachAxis(axisX);
        area->attachAxis(axisY);
    }

    if (!xVals.isEmpty())
    {
        axisX->setRange(xVals.first(), xVals.last());
        axisY->setRange(0.0, maxY * 1.08);
    }

    styleAxes(chart, m_dark);

    HoverChartView* view = new HoverChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->rebuildPointCache();
    return view;
}

// ─────────────────────────────────────────────────────────────────────────────
// Stacked bar chart
// ─────────────────────────────────────────────────────────────────────────────

HoverChartView* ChartBuilder::createStackedBarChart(const DataRows& data,
                                                 const Dataset&  dataset,
                                                 const QString&  title)
{
    QChart* chart = new QChart();
    applyBaseStyle(chart, m_dark);
    chart->setTitle(title.isEmpty() ? dataset.name : title);

    // Resolve keys
    QString xCol = data.isEmpty() ? dataset.xAxis : resolveKey(data.first(), dataset.xAxis);
    if (xCol.isEmpty()) xCol = dataset.xAxis;

    QStringList rawYKeys = dataset.yKeys();
    QStringList yKeys;
    if (!data.isEmpty())
    {
        for (const QString& k : rawYKeys)
        {
            QString r = resolveKey(data.first(), k);
            if (!r.isEmpty()) yKeys.append(r);
        }
    }
    if (yKeys.isEmpty()) yKeys = rawYKeys;

    // Collect X labels; sample to <= 20
    QStringList xLabels;
    for (const DataRow& row : data)
    {
        QString x = row.value(xCol);
        if (!x.isEmpty() && !xLabels.contains(x))
            xLabels.append(x);
    }
    std::sort(xLabels.begin(), xLabels.end());

    if (xLabels.size() > 20)
    {
        QStringList sampled;
        double step = static_cast<double>(xLabels.size()) / 20.0;
        for (int i = 0; i < 20; ++i)
            sampled.append(xLabels[qRound(i * step)]);
        xLabels = sampled;
    }

    QMap<QString, DataRow> rowMap;
    for (const DataRow& row : data)
        rowMap[row.value(xCol)] = row;

    QStackedBarSeries* barSeries = new QStackedBarSeries();

    for (int ci = 0; ci < yKeys.size(); ++ci)
    {
        const QString& key = yKeys[ci];
        QString label = dataset.columns.value(key, dataset.columns.value(key.toLower(), key));
        QBarSet* barSet = new QBarSet(label);
        barSet->setColor(Helpers::seriesColor(ci));

        for (const QString& xl : xLabels)
        {
            bool ok;
            double v = rowMap.value(xl).value(key).toDouble(&ok);
            barSet->append(ok ? v : 0.0);
        }
        barSeries->append(barSet);
    }

    chart->addSeries(barSeries);

    QBarCategoryAxis* axisX = new QBarCategoryAxis();
    axisX->append(xLabels);
    axisX->setTitleText(dataset.xAxis);
    chart->addAxis(axisX, Qt::AlignBottom);
    barSeries->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis();
    axisY->setTitleText(dataset.units);
    chart->addAxis(axisY, Qt::AlignLeft);
    barSeries->attachAxis(axisY);

    styleAxes(chart, m_dark);

    HoverChartView* view = new HoverChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->rebuildPointCache();
    return view;
}

// ─────────────────────────────────────────────────────────────────────────────
// Grouped bar chart — for wide_fuel_year snapshot datasets
//
// Layout: X axis = countries (up to 30 most-populated),
//         one QBarSet per fuel type, grouped side-by-side.
// "Total" fuel is excluded from the grouped bars to avoid double-counting,
// but a "Total" QBarSet is added as the last (greyed) bar so it's visible.
//
// If there are > 20 countries the chart will label every other tick to keep
// the X axis readable.
// ─────────────────────────────────────────────────────────────────────────────

#include <QtCharts/QBarSeries>

HoverChartView* ChartBuilder::createGroupedBarChart(const DataRows& data,
                                                     const Dataset&  dataset,
                                                     const QString&  title)
{
    QChart* chart = new QChart();
    applyBaseStyle(chart, m_dark);
    chart->setTitle(title.isEmpty() ? dataset.name : title);

    // ── Collect country names (X categories) ─────────────────────────────────
    QStringList countries;
    for (const DataRow& row : data)
    {
        QString c = row.value("entity");
        if (c.isEmpty()) c = row.value("country");
        if (!c.isEmpty() && !countries.contains(c))
            countries.append(c);
    }

    // Cap at 30 countries for readability
    if (countries.size() > 30)
        countries = countries.mid(0, 30);

    // Build entity → DataRow map for fast lookup
    QMap<QString, DataRow> rowMap;
    for (const DataRow& row : data)
    {
        QString c = row.value("entity");
        if (c.isEmpty()) c = row.value("country");
        if (!c.isEmpty())
            rowMap[c] = row;
    }

    // ── Resolve which y-keys actually exist in the data ───────────────────────
    const DataRow& sample = data.first();
    QStringList allYKeys;
    for (const QString& k : dataset.yKeys())
    {
        // exact match
        if (sample.contains(k)) { allYKeys.append(k); continue; }
        // case-insensitive
        for (const QString& rk : sample.keys())
            if (rk.toLower() == k.toLower()) { allYKeys.append(rk); break; }
    }
    // Fallback: auto-detect numeric columns
    if (allYKeys.isEmpty())
    {
        for (const QString& k : sample.keys())
        {
            if (k == "entity" || k == "country" || k == "year") continue;
            bool ok; sample.value(k).toDouble(&ok);
            if (ok) allYKeys.append(k);
        }
    }

    // Separate "total" from fuel keys (total goes last, greyed)
    QStringList fuelKeys, totalKeys;
    for (const QString& k : allYKeys)
    {
        if (k.toLower().contains("total"))
            totalKeys.append(k);
        else
            fuelKeys.append(k);
    }
    // Build ordered list: fuels first, then total
    QStringList orderedKeys = fuelKeys + totalKeys;

    if (orderedKeys.isEmpty() || countries.isEmpty())
    {
        styleAxes(chart, m_dark);
        HoverChartView* v = new HoverChartView(chart);
        v->setRenderHint(QPainter::Antialiasing);
        v->rebuildPointCache();
        return v;
    }

    // ── Build one QBarSet per fuel ────────────────────────────────────────────
    QBarSeries* barSeries = new QBarSeries();
    double maxVal = 0.0;

    for (int ci = 0; ci < orderedKeys.size(); ++ci)
    {
        const QString& key = orderedKeys[ci];
        QString label = dataset.columns.value(key,
                        dataset.columns.value(key.toLower(), key));

        QBarSet* barSet = new QBarSet(label);

        // Total gets a muted grey so it's visually distinct
        bool isTotal = key.toLower().contains("total");
        QColor col = isTotal ? QColor(m_dark ? "#475569" : "#94a3b8")
                             : Helpers::seriesColor(ci);
        barSet->setColor(col);
        barSet->setBorderColor(col.darker(120));

        for (const QString& country : countries)
        {
            bool ok;
            double v = rowMap.value(country).value(key).toDouble(&ok);
            double val = (ok && v > 0) ? v : 0.0;
            barSet->append(val);
            maxVal = qMax(maxVal, val);
        }

        barSeries->append(barSet);
    }

    chart->addSeries(barSeries);

    // ── Axes ─────────────────────────────────────────────────────────────────
    QBarCategoryAxis* axisX = new QBarCategoryAxis();
    axisX->append(countries);
    axisX->setTitleText("Country / Region");

    // Rotate labels if many countries
    if (countries.size() > 10)
        axisX->setLabelsAngle(-45);

    chart->addAxis(axisX, Qt::AlignBottom);
    barSeries->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis();
    axisY->setTitleText(dataset.units);
    axisY->setRange(0.0, maxVal * 1.12);
    chart->addAxis(axisY, Qt::AlignLeft);
    barSeries->attachAxis(axisY);

    // Move legend to right side for wide charts with many fuel categories
    chart->legend()->setAlignment(Qt::AlignRight);

    styleAxes(chart, m_dark);

    HoverChartView* view = new HoverChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->rebuildPointCache();
    return view;
}
