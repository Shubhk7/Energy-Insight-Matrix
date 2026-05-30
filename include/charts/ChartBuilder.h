#pragma once

#include "data/DataModels.h"
#include "ui/HoverChartView.h"
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QAreaSeries>
#include <QtCharts/QStackedBarSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarCategoryAxis>

class ChartBuilder
{
public:
    ChartBuilder() = default;

    void setDark(bool dark);

    // All factory methods now return HoverChartView (subclass of QChartView)
    HoverChartView* createChart(const DataRows& rawData,
                                const Dataset&  dataset,
                                const QString&  titleOverride = {},
                                const QString&  typeOverride  = {});

    HoverChartView* createLineChart(const DataRows& data,
                                    const Dataset&  dataset,
                                    const QString&  title = {});

    HoverChartView* createStackedAreaChart(const DataRows& data,
                                           const Dataset&  dataset,
                                           const QString&  title = {});

    HoverChartView* createStackedBarChart(const DataRows& data,
                                          const Dataset&  dataset,
                                          const QString&  title = {});

    // Snapshot/fuel-year data: grouped bar per country, one QBarSet per fuel
    HoverChartView* createGroupedBarChart(const DataRows& data,
                                          const Dataset&  dataset,
                                          const QString&  title = {});

    void applyTheme(QChartView* view, bool dark);

private:
    void styleChart(QChart* chart, bool dark);
    bool m_dark = true;
};
