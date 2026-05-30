#include <QApplication>
#include <QStackedWidget>
#include <QTimer>
#include <QDebug>

#include "ui/Dashboard.h"
#include "ui/DetailView.h"
#include "ui/CompareView.h"
#include "ui/ChatPanel.h"
#include "core/DatasetManager.h"
#include "core/NetworkManager.h"
#include "core/AIManager.h"
#include "data/CSVParser.h"
#include "data/SecondaryCSVParser.h"
#include "data/CacheManager.h"
#include "charts/ChartBuilder.h"
#include "utils/Config.h"
#include "utils/Helpers.h"

// ─────────────────────────────────────────────────────────────────────────────
// State
// ─────────────────────────────────────────────────────────────────────────────
struct AppState {
    Dataset  currentDataset;
    DataRows currentRows;
    DataRows filteredRows;      // rows after country filter applied

    Dataset  leftDataset;
    DataRows leftRows;
    Dataset  rightDataset;
    DataRows rightRows;

    QMap<int, QString> cardTypeOverrides;
    QStringList        activeCountries;   // empty = all
};

// ─────────────────────────────────────────────────────────────────────────────
// Apply country filter
// ─────────────────────────────────────────────────────────────────────────────
static DataRows applyCountryFilter(const DataRows& rows,
                                   const QStringList& countries)
{
    if (countries.isEmpty()) return rows;  // no filter

    QSet<QString> countrySet(countries.begin(), countries.end());
    DataRows result;
    result.reserve(rows.size());
    for (const DataRow& row : rows) {
        QString entity = row.value("entity");
        if (countrySet.contains(entity))
            result.append(row);
    }
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Extract unique countries from rows
// ─────────────────────────────────────────────────────────────────────────────
static QStringList extractCountries(const DataRows& rows)
{
    QStringList countries;
    QSet<QString> seen;
    for (const DataRow& row : rows) {
        QString e = row.value("entity");
        if (!e.isEmpty() && !seen.contains(e)) {
            seen.insert(e);
            countries.append(e);
        }
    }
    return countries;
}

// ─────────────────────────────────────────────────────────────────────────────
// Render dashboard
// ─────────────────────────────────────────────────────────────────────────────
static void renderDataset(Dashboard*    dashboard,
                          ChartBuilder& chartBuilder,
                          AppState&     state)
{
    // Apply country filter
    state.filteredRows = applyCountryFilter(state.currentRows, state.activeCountries);
    const DataRows& rows    = state.filteredRows;
    const Dataset&  dataset = state.currentDataset;

    if (rows.isEmpty() && !state.currentRows.isEmpty()) {
        dashboard->showStatusMessage(
            "No rows match the selected countries. Try removing the filter.", true);
        return;
    }
    if (rows.isEmpty()) {
        dashboard->showStatusMessage("Parsed 0 rows — check CSV format or dataset path.", true);
        return;
    }

    QList<QChartView*> charts;
    charts.append(chartBuilder.createChart(rows, dataset));

    QStringList yKeys = dataset.yKeys();
    for (int i = 0; i < yKeys.size() && charts.size() < 6; ++i) {
        Dataset single = dataset;
        single.columns.clear();
        single.columns[yKeys[i]] = dataset.columns.value(yKeys[i], yKeys[i]);
        QString override = state.cardTypeOverrides.value(charts.size(), "line");
        single.defaultChart = override;
        single.name = dataset.columns.value(yKeys[i], yKeys[i]);
        charts.append(chartBuilder.createChart(rows, single, {}, override));
    }
    for (int i = 0; charts.size() < 6 && !yKeys.isEmpty(); ++i) {
        Dataset single = dataset;
        single.columns.clear();
        int ki = i % yKeys.size();
        single.columns[yKeys[ki]] = dataset.columns.value(yKeys[ki], yKeys[ki]);
        QString override = state.cardTypeOverrides.value(charts.size(), "line");
        single.defaultChart = override;
        single.name = dataset.name + " · " + dataset.columns.value(yKeys[ki], yKeys[ki]);
        charts.append(chartBuilder.createChart(rows, single, {}, override));
    }

    dashboard->setCharts(charts);

    QList<KPISummary> kpis = Helpers::computeKPIs(rows, dataset);
    dashboard->setKPIs(kpis);

    if (dashboard->chatPanel())
        dashboard->chatPanel()->setDatasetContext(dataset, rows);

    QString countryNote;
    if (!state.activeCountries.isEmpty())
        countryNote = " · " + QString::number(state.activeCountries.size()) + " countries filtered";

    dashboard->showStatusMessage(
        dataset.name + " — " + QString::number(rows.size()) + " rows · "
        + QString::number(charts.size()) + " charts"
        + (kpis.isEmpty() ? "" : " · " + QString::number(kpis.size()) + " KPIs")
        + countryNote
    );
}

// ─────────────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Energy Insight Matrix");
    app.setApplicationVersion("9.0");

    Config config;
    if (!config.load("config/config.json"))
        qWarning() << "main: Could not load config.json";

    DatasetManager   datasetMgr;
    if (!datasetMgr.loadIndex("config/index.json"))
        qWarning() << "main: Could not load index.json";

    NetworkManager   network;
    CSVParser        parser;
    SecondaryCSVParser secParser;
    CacheManager     cache;
    ChartBuilder     chartBuilder;
    AIManager        ai;

    chartBuilder.setDark(config.isDarkMode());
    ai.setApiKey(config.geminiApiKey());
    ai.setOllamaUrl(config.ollamaUrl());
    ai.setOnlineMode(config.data().aiUseOnline);

    AppState state;

    // ── Views ────────────────────────────────────────────────────────────────
    QStackedWidget* stack   = new QStackedWidget();
    Dashboard*      dash    = new Dashboard();
    DetailView*     detail  = new DetailView();
    CompareView*    compare = new CompareView();

    stack->addWidget(dash);     // 0
    stack->addWidget(detail);   // 1
    stack->addWidget(compare);  // 2
    stack->setCurrentIndex(0);

    dash->populateDatasetList(datasetMgr.allDatasets());
    compare->setDatasets(datasetMgr.allDatasets());
    dash->applyTheme(config.isDarkMode());
    detail->applyTheme(config.isDarkMode());
    compare->applyTheme(config.isDarkMode());

    if (config.isFullscreen())
        stack->showMaximized();
    else {
        stack->resize(1440, 900);
        stack->show();
    }

    // ── Load helper ──────────────────────────────────────────────────────────
    enum class LoadTarget { Main, CompareLeft, CompareRight };
    LoadTarget pendingTarget    = LoadTarget::Main;
    QString    pendingChartType;
    // For wide_merged: store first file's data while waiting for second
    bool       pendingMerge     = false;
    QByteArray pendingMergeData1;
    QString    pendingMergeKey1;
    QString    pendingMergeKey2;
    QString    pendingMergePath2;

    auto doLoad = [&](const QString& datasetId, bool forceRefresh,
                       LoadTarget target = LoadTarget::Main,
                       const QString& chartType = {})
    {
        Dataset d = datasetMgr.getById(datasetId);
        if (!d.isValid()) {
            dash->showStatusMessage("Unknown dataset: " + datasetId, true);
            return;
        }

        pendingTarget    = target;
        pendingChartType = chartType;
        pendingMerge     = false;

        if (target == LoadTarget::Main) state.currentDataset = d;
        else if (target == LoadTarget::CompareLeft)  state.leftDataset  = d;
        else                                          state.rightDataset = d;

        // ── Cache path ────────────────────────────────────────────────────
        bool useCache = !forceRefresh && config.data().cacheEnabled && cache.cacheExists(datasetId);

        if (useCache) {
            QByteArray raw = cache.loadFromCache(datasetId);
            DataRows rows;

            if (d.format == "wide") {
                rows = secParser.parse(raw, d.metricKey);
            } else if (d.format == "wide_merged") {
                QString key2 = datasetId + "__2";
                if (cache.cacheExists(key2)) {
                    QByteArray raw2 = cache.loadFromCache(key2);
                    rows = secParser.parseMerged(raw, d.metricKeys.value(0),
                                                  raw2, d.metricKeys.value(1));
                } else {
                    useCache = false; // fall through to network
                }
            } else if (d.format == "wide_fuel_year") {
                rows = secParser.parseFuelYear(raw, d.fuelKeyMap);
            } else {
                rows = parser.parse(raw);
            }

            if (useCache) {
                if (target == LoadTarget::Main) {
                    state.currentRows = rows;
                    QStringList countries = extractCountries(rows);
                    dash->populateCountries(countries);
                    renderDataset(dash, chartBuilder, state);
                } else if (target == LoadTarget::CompareLeft) {
                    state.leftRows = rows;
                    Dataset ds = d; if (!chartType.isEmpty()) ds.defaultChart = chartType;
                    compare->setLeftChart(chartBuilder.createChart(rows, ds, {}, chartType));
                } else {
                    state.rightRows = rows;
                    Dataset ds = d; if (!chartType.isEmpty()) ds.defaultChart = chartType;
                    compare->setRightChart(chartBuilder.createChart(rows, ds, {}, chartType));
                }
                return;
            }
        }
        dash->setLoading(true, "Downloading " + d.name + "…");

        if (d.format == "wide_merged") {
            // First download: file 1 (consumption)
            pendingMerge     = true;
            pendingMergeKey1 = d.metricKeys.value(0);
            pendingMergeKey2 = d.metricKeys.value(1);
            pendingMergePath2 = datasetMgr.primaryUrl() + d.paths.value("generation");
            QString url1 = datasetMgr.primaryUrl() + d.paths.value("consumption");
            QString fb1  = datasetMgr.fallbackUrl() + d.paths.value("consumption");
            network.get(url1, fb1);
        } else {
            network.get(datasetMgr.primaryUrl() + d.path,
                        datasetMgr.fallbackUrl() + d.path);
        }
    };

    // ── Network response ────────────────────────────────────────────────────
    QObject::connect(&network, &NetworkManager::requestFinished,
                     [&](QByteArray data, QString)
    {
        // ── Step 1 of 2: first file of a merged dataset ───────────────────
        if (pendingMerge) {
            pendingMerge = false;
            pendingMergeData1 = data;
            // Kick off second download
            dash->setLoading(true, "Downloading " + state.currentDataset.name + " (2/2)…");
            network.get(pendingMergePath2, pendingMergePath2);
            return;
        }

        // ── Normal or second-file response ────────────────────────────────
        dash->setLoading(false);
        if (data.isEmpty()) {
            dash->showStatusMessage("Empty response from server.", true);
            return;
        }

        Dataset* tgt; DataRows* rowTarget;
        if (pendingTarget == LoadTarget::Main) {
            tgt = &state.currentDataset; rowTarget = &state.currentRows;
        } else if (pendingTarget == LoadTarget::CompareLeft) {
            tgt = &state.leftDataset;  rowTarget = &state.leftRows;
        } else {
            tgt = &state.rightDataset; rowTarget = &state.rightRows;
        }

        if (config.data().cacheEnabled && tgt->isValid()) {
            if (tgt->format == "wide_merged") {
                cache.saveToCache(tgt->id, pendingMergeData1);
                cache.saveToCache(tgt->id + "__2", data);
            } else {
                cache.saveToCache(tgt->id, data);
            }
        }

        // Parse
        if (tgt->format == "wide")
            *rowTarget = secParser.parse(data, tgt->metricKey);
        else if (tgt->format == "wide_merged")
            *rowTarget = secParser.parseMerged(pendingMergeData1, tgt->metricKeys.value(0),
                                                data,             tgt->metricKeys.value(1));
        else if (tgt->format == "wide_fuel_year")
            *rowTarget = secParser.parseFuelYear(data, tgt->fuelKeyMap);
        else
            *rowTarget = parser.parse(data);

        if (pendingTarget == LoadTarget::Main) {
            QStringList countries = extractCountries(*rowTarget);
            dash->populateCountries(countries);
            renderDataset(dash, chartBuilder, state);
        } else if (pendingTarget == LoadTarget::CompareLeft) {
            Dataset ds = *tgt; if (!pendingChartType.isEmpty()) ds.defaultChart = pendingChartType;
            compare->setLeftChart(chartBuilder.createChart(*rowTarget, ds, {}, pendingChartType));
        } else {
            Dataset ds = *tgt; if (!pendingChartType.isEmpty()) ds.defaultChart = pendingChartType;
            compare->setRightChart(chartBuilder.createChart(*rowTarget, ds, {}, pendingChartType));
        }
    });

    QObject::connect(&network, &NetworkManager::requestFailed,
                     [&](const QString& error)
    {
        pendingMerge = false;
        dash->setLoading(false);
        if (state.currentDataset.isValid() && cache.cacheExists(state.currentDataset.id)) {
            QByteArray raw = cache.loadFromCache(state.currentDataset.id);
            if (state.currentDataset.format == "wide")
                state.currentRows = secParser.parse(raw, state.currentDataset.metricKey);
            else if (state.currentDataset.format == "wide_merged") {
                QString key2 = state.currentDataset.id + "__2";
                if (cache.cacheExists(key2)) {
                    QByteArray raw2 = cache.loadFromCache(key2);
                    state.currentRows = secParser.parseMerged(
                        raw,  state.currentDataset.metricKeys.value(0),
                        raw2, state.currentDataset.metricKeys.value(1));
                }
            } else if (state.currentDataset.format == "wide_fuel_year") {
                state.currentRows = secParser.parseFuelYear(raw, state.currentDataset.fuelKeyMap);
            } else {
                state.currentRows = parser.parse(raw);
            }
            dash->populateCountries(extractCountries(state.currentRows));
            renderDataset(dash, chartBuilder, state);
        } else {
            dash->showStatusMessage("Network error: " + error, true);
        }
    });

    // ── Dashboard signals ────────────────────────────────────────────────────

    QObject::connect(dash, &Dashboard::datasetRequested,
                     [&](const QString& id) {
                         state.activeCountries.clear();
                         doLoad(id, false);
                     });

    QObject::connect(dash, &Dashboard::datasetRefreshRequested,
                     [&](const QString& id) {
                         state.activeCountries.clear();
                         cache.clearCache(id); doLoad(id, true);
                     });

    QObject::connect(dash, &Dashboard::themeToggled, [&](bool dark) {
        chartBuilder.setDark(dark);
        detail->applyTheme(dark);
        compare->applyTheme(dark);
        if (!state.currentRows.isEmpty() && state.currentDataset.isValid())
            renderDataset(dash, chartBuilder, state);
    });

    // Country filter changed
    QObject::connect(dash, &Dashboard::countryFilterChanged,
                     [&](const QStringList& countries) {
                         state.activeCountries = countries;
                         if (!state.currentRows.isEmpty() && state.currentDataset.isValid())
                             renderDataset(dash, chartBuilder, state);
                     });

    // Chart expand → DetailView
    QObject::connect(dash, &Dashboard::chartExpandRequested, [&](int chartIndex)
    {
        if (state.filteredRows.isEmpty() || !state.currentDataset.isValid()) return;
        const DataRows& rows = state.filteredRows.isEmpty()
                               ? state.currentRows : state.filteredRows;

        Dataset ds = state.currentDataset;
        if (chartIndex > 0) {
            QStringList yKeys = ds.yKeys();
            int ki = (chartIndex - 1) % yKeys.size();
            Dataset single = ds;
            single.columns.clear();
            single.columns[yKeys[ki]] = ds.columns.value(yKeys[ki], yKeys[ki]);
            single.defaultChart = state.cardTypeOverrides.value(chartIndex, "line");
            single.name = ds.columns.value(yKeys[ki], yKeys[ki]);
            ds = single;
        }

        HoverChartView* hv = chartBuilder.createChart(rows, ds);
        detail->setDataset(state.currentDataset);
        detail->setChart(hv);
        detail->setInsight("");
        stack->setCurrentIndex(1);
    });

    QObject::connect(dash, &Dashboard::chartTypeChangeRequested,
                     [&](int idx, const QString& type) {
                         state.cardTypeOverrides[idx] = type;
                         if (!state.currentRows.isEmpty() && state.currentDataset.isValid())
                             renderDataset(dash, chartBuilder, state);
                     });

    QObject::connect(dash, &Dashboard::compareRequested, [&]() {
        const DataRows& rows = state.filteredRows.isEmpty()
                               ? state.currentRows : state.filteredRows;
        if (state.currentDataset.isValid() && !rows.isEmpty()) {
            compare->setLeftChart(chartBuilder.createChart(rows, state.currentDataset));
            state.leftDataset = state.currentDataset;
            state.leftRows    = rows;
        }
        stack->setCurrentIndex(2);
    });

    QObject::connect(detail, &DetailView::backPressed, [&]() { stack->setCurrentIndex(0); });
    QObject::connect(compare, &CompareView::backPressed, [&]() { stack->setCurrentIndex(0); });

    // DetailView AI
    QObject::connect(detail, &DetailView::insightRequested,
                     [&](const QString&, const QString& modelId)
    {
        if (!state.currentDataset.isValid()) return;
        detail->setAIStatus("Contacting AI…");
        ai.setOnlineMode(!modelId.startsWith("ollama:"));
        QString prompt = Helpers::buildAnalysisPrompt(
            state.currentDataset,
            state.filteredRows.isEmpty() ? state.currentRows : state.filteredRows);
        ai.generateInsight(prompt, modelId);
    });

    // CompareView
    QObject::connect(compare, &CompareView::leftDatasetChangeRequested,
                     [&](const QString& dsId, const QString& ctype) {
                         doLoad(dsId, false, LoadTarget::CompareLeft, ctype); });
    QObject::connect(compare, &CompareView::rightDatasetChangeRequested,
                     [&](const QString& dsId, const QString& ctype) {
                         doLoad(dsId, false, LoadTarget::CompareRight, ctype); });

    // AI responses
    QObject::connect(&ai, &AIManager::responseReady, [&](const QString& response) {
        if (stack->currentIndex() == 1) detail->setInsight(response);
    });
    QObject::connect(&ai, &AIManager::statusChanged, [&](const QString& status) {
        dash->showStatusMessage("AI: " + status);
        if (stack->currentIndex() == 1) detail->setAIStatus(status);
    });
    QObject::connect(&ai, &AIManager::errorOccurred, [&](const QString& error) {
        if (stack->currentIndex() == 1) {
            detail->setInsight("Error: " + error);
            detail->setAIStatus("Error");
        }
        if (dash->chatPanel()) dash->chatPanel()->appendAIMessage("⚠️ " + error);
    });

    // ChatPanel signals
    ChatPanel* chatPanel = dash->chatPanel();

    QObject::connect(chatPanel, &ChatPanel::messageSent,
                     [&](const QString& msg, const QString& modelId, const QString& ctx)
    {
        if (!config.data().aiEnabled) {
            chatPanel->appendAIMessage("AI is disabled in config.json.");
            return;
        }
        ai.setOnlineMode(!modelId.startsWith("ollama:"));
        ai.chat(msg, ctx, modelId);
    });

    QObject::connect(chatPanel, &ChatPanel::summariseRequested,
                     [&](const QString& modelId)
    {
        if (!config.data().aiEnabled) { chatPanel->appendAIMessage("AI is disabled."); return; }
        const DataRows& rows = state.filteredRows.isEmpty()
                               ? state.currentRows : state.filteredRows;
        if (rows.isEmpty() || !state.currentDataset.isValid()) {
            chatPanel->appendAIMessage("Please load a dataset first.");
            return;
        }
        ai.setOnlineMode(!modelId.startsWith("ollama:"));
        QString prompt =
            "Provide a concise plain-language summary of this energy dataset. "
            "Include: what it measures, the time span, the biggest values, "
            "and 2-3 key takeaways a non-expert would find interesting.\n\n"
            + Helpers::buildAnalysisPrompt(state.currentDataset, rows);
        ai.chat(prompt, {}, modelId);
    });

    QObject::connect(chatPanel, &ChatPanel::analyseRequested,
                     [&](const QString& modelId)
    {
        if (!config.data().aiEnabled) { chatPanel->appendAIMessage("AI is disabled."); return; }
        const DataRows& rows = state.filteredRows.isEmpty()
                               ? state.currentRows : state.filteredRows;
        if (rows.isEmpty() || !state.currentDataset.isValid()) {
            chatPanel->appendAIMessage("Please load a dataset first.");
            return;
        }
        ai.setOnlineMode(!modelId.startsWith("ollama:"));
        ai.chat(Helpers::buildAnalysisPrompt(state.currentDataset, rows), {}, modelId);
    });

    QObject::connect(&ai, &AIManager::chatResponseReady, [&](const QString& response) {
        if (dash->chatPanel()) {
            dash->chatPanel()->appendAIMessage(response);
            dash->chatPanel()->setAIStatus("Ready");
        }
    });

    // Unused signal from dashboard (kept for compat)
    QObject::connect(dash, &Dashboard::aiInsightRequested, [&](const QString&) {});

    // ── Auto-load ─────────────────────────────────────────────────────────────
    QString defaultId = config.defaultDataset();
    if (defaultId.isEmpty()) {
        QList<Dataset> all = datasetMgr.allDatasets();
        if (!all.isEmpty()) defaultId = all.first().id;
    }
    if (!defaultId.isEmpty() && datasetMgr.getById(defaultId).isValid())
        QTimer::singleShot(300, [&, defaultId]() { doLoad(defaultId, false); });

        return app.exec();
}
