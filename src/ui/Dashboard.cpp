#include "ui/Dashboard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QFrame>
#include <QFont>
#include <QProgressBar>
#include <QSizePolicy>
#include <QStandardItemModel>
#include <QDebug>

Dashboard::Dashboard(QWidget* parent)
    : QMainWindow(parent)
    , m_dark(true)
{
    setWindowTitle("Energy Insight Matrix");
    setMinimumSize(1280, 760);

    m_central = new QWidget(this);
    setCentralWidget(m_central);

    m_mainLayout = new QVBoxLayout(m_central);
    m_mainLayout->setSpacing(0);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);

    buildTopBar();
    buildKPIRow();
    buildChartGrid();
    buildChatPanel();
    buildStatusBar();

    applyTheme(m_dark);
}

// ─────────────────────────────────────────────────────────────────────────────

void Dashboard::buildTopBar()
{
    m_topBar = new QFrame(m_central);
    m_topBar->setObjectName("topBar");
    m_topBar->setFixedHeight(72);

    QHBoxLayout* hb = new QHBoxLayout(m_topBar);
    hb->setContentsMargins(24, 0, 24, 0);
    hb->setSpacing(10);

    QVBoxLayout* titleBlock = new QVBoxLayout();
    titleBlock->setSpacing(2);

    m_titleLabel = new QLabel("Energy Insight Matrix");
    m_titleLabel->setObjectName("titleLabel");
    QFont tf; tf.setPointSize(16); tf.setBold(true);
    m_titleLabel->setFont(tf);

    m_subtitleLabel = new QLabel("Global Energy Consumption Intelligence  |  Powered by AI");
    m_subtitleLabel->setObjectName("subtitleLabel");
    QFont sf; sf.setPointSize(8);
    m_subtitleLabel->setFont(sf);

    titleBlock->addWidget(m_titleLabel);
    titleBlock->addWidget(m_subtitleLabel);
    hb->addLayout(titleBlock);
    hb->addStretch();

    QLabel* selectLabel = new QLabel("Dataset:");
    selectLabel->setObjectName("selectorLabel");

    m_datasetCombo = new QComboBox();
    m_datasetCombo->setObjectName("datasetCombo");
    m_datasetCombo->setMinimumWidth(200);
    m_datasetCombo->setMinimumHeight(34);

    m_loadBtn = new QPushButton("Load");
    m_loadBtn->setObjectName("loadBtn");
    m_loadBtn->setMinimumHeight(34);
    m_loadBtn->setMinimumWidth(80);
    m_loadBtn->setCursor(Qt::PointingHandCursor);
    m_loadBtn->setToolTip("Load dataset (uses cache if available)");
    connect(m_loadBtn, &QPushButton::clicked, this, &Dashboard::onLoadClicked);

    m_refreshBtn = new QPushButton("Refresh");
    m_refreshBtn->setObjectName("refreshBtn");
    m_refreshBtn->setMinimumHeight(34);
    m_refreshBtn->setMinimumWidth(80);
    m_refreshBtn->setCursor(Qt::PointingHandCursor);
    m_refreshBtn->setToolTip("Force re-download from API");
    connect(m_refreshBtn, &QPushButton::clicked, this, &Dashboard::onRefreshClicked);

    // Compare button
    m_compareBtn = new QPushButton("⚖  Compare");
    m_compareBtn->setObjectName("compareBtn");
    m_compareBtn->setMinimumHeight(34);
    m_compareBtn->setMinimumWidth(100);
    m_compareBtn->setCursor(Qt::PointingHandCursor);
    m_compareBtn->setToolTip("Compare two datasets side by side");
    connect(m_compareBtn, &QPushButton::clicked, this, &Dashboard::compareRequested);

    m_themeBtn = new QPushButton("Light Mode");
    m_themeBtn->setObjectName("themeBtn");
    m_themeBtn->setCheckable(true);
    m_themeBtn->setChecked(false);
    m_themeBtn->setMinimumHeight(34);
    m_themeBtn->setMinimumWidth(100);
    m_themeBtn->setCursor(Qt::PointingHandCursor);
    connect(m_themeBtn, &QPushButton::toggled, this, &Dashboard::onThemeToggled);

    // Country filter — compact pill button lives in the top bar
    m_countryFilter = new CountryFilterWidget(m_topBar);
    m_countryFilter->setFixedHeight(32);
    connect(m_countryFilter, &CountryFilterWidget::filterChanged,
            this, &Dashboard::countryFilterChanged);

    hb->addWidget(selectLabel);
    hb->addWidget(m_datasetCombo);
    hb->addWidget(m_loadBtn);
    hb->addWidget(m_refreshBtn);
    hb->addSpacing(8);
    hb->addWidget(m_countryFilter);
    hb->addSpacing(4);
    hb->addWidget(m_compareBtn);
    hb->addSpacing(4);
    hb->addWidget(m_themeBtn);

    m_mainLayout->addWidget(m_topBar);

    QFrame* sep = new QFrame(m_central);
    sep->setObjectName("topSep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    m_mainLayout->addWidget(sep);
}

void Dashboard::buildKPIRow()
{
    m_kpiFrame = new QFrame(m_central);
    m_kpiFrame->setObjectName("kpiFrame");
    m_kpiFrame->setFixedHeight(100);

    m_kpiLayout = new QHBoxLayout(m_kpiFrame);
    m_kpiLayout->setContentsMargins(20, 12, 20, 12);
    m_kpiLayout->setSpacing(12);

    QLabel* ph = new QLabel("Load a dataset to see key performance indicators");
    ph->setObjectName("kpiPlaceholder");
    ph->setAlignment(Qt::AlignCenter);
    m_kpiLayout->addWidget(ph);

    m_mainLayout->addWidget(m_kpiFrame);
}

void Dashboard::buildChartGrid()
{
    m_scrollArea = new QScrollArea(m_central);
    m_scrollArea->setObjectName("chartScrollArea");
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setWidgetResizable(true);

    m_chartContainer = new QWidget();
    m_chartContainer->setObjectName("chartContainer");

    m_gridLayout = new QGridLayout(m_chartContainer);
    m_gridLayout->setSpacing(12);
    m_gridLayout->setContentsMargins(20, 16, 20, 16);
    m_gridLayout->setColumnStretch(0, 1);
    m_gridLayout->setColumnStretch(1, 1);
    m_gridLayout->setColumnStretch(2, 1);

    m_scrollArea->setWidget(m_chartContainer);

    // Loading overlay
    m_loadingOverlay = new QFrame(m_central);
    m_loadingOverlay->setObjectName("loadingOverlay");
    m_loadingOverlay->hide();

    QVBoxLayout* lv = new QVBoxLayout(m_loadingOverlay);
    lv->setAlignment(Qt::AlignCenter);

    m_loadingLabel = new QLabel("Fetching dataset...");
    m_loadingLabel->setObjectName("loadingLabel");
    m_loadingLabel->setAlignment(Qt::AlignCenter);
    QFont lf; lf.setPointSize(12); lf.setBold(true);
    m_loadingLabel->setFont(lf);

    m_progressBar = new QProgressBar();
    m_progressBar->setObjectName("progressBar");
    m_progressBar->setRange(0, 0);
    m_progressBar->setFixedWidth(280);
    m_progressBar->setFixedHeight(5);
    m_progressBar->setTextVisible(false);

    lv->addWidget(m_loadingLabel);
    lv->addSpacing(12);
    lv->addWidget(m_progressBar, 0, Qt::AlignCenter);

    m_mainLayout->addWidget(m_scrollArea, 1);
}

void Dashboard::buildChatPanel()
{
    QFrame* sep = new QFrame(m_central);
    sep->setObjectName("aiSep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    m_mainLayout->addWidget(sep);

    m_chatPanel = new ChatPanel(m_central);
    m_mainLayout->addWidget(m_chatPanel);
}

void Dashboard::buildStatusBar()
{
    QFrame* statusFrame = new QFrame(m_central);
    statusFrame->setObjectName("statusFrame");
    statusFrame->setFixedHeight(26);

    QHBoxLayout* hb = new QHBoxLayout(statusFrame);
    hb->setContentsMargins(16, 0, 16, 0);

    m_statusLabel = new QLabel("Ready.");
    m_statusLabel->setObjectName("statusLabel");
    QFont sf; sf.setPointSize(8);
    m_statusLabel->setFont(sf);

    QLabel* versionLabel = new QLabel("Energy Insight Matrix  v9.0");
    versionLabel->setObjectName("versionLabel");
    versionLabel->setFont(sf);
    versionLabel->setAlignment(Qt::AlignRight);

    hb->addWidget(m_statusLabel, 1);
    hb->addWidget(versionLabel);

    m_mainLayout->addWidget(statusFrame);
}

// ─────────────────────────────────────────────────────────────────────────────
// Public API
// ─────────────────────────────────────────────────────────────────────────────

void Dashboard::populateDatasetList(const QList<Dataset>& datasets)
{
    m_datasets = datasets;
    m_datasetCombo->blockSignals(true);
    m_datasetCombo->clear();
    m_comboIndexToDataset.clear();  // combo row index → dataset index

    bool inSecondary = false;
    for (int di = 0; di < datasets.size(); ++di) {
        const Dataset& d = datasets[di];

        if (!inSecondary && d.category == "secondary") {
            // Insert a disabled separator label
            m_datasetCombo->addItem("── Secondary (BP/SRWE) ──");
            int sepRow = m_datasetCombo->count() - 1;
            auto* model = qobject_cast<QStandardItemModel*>(m_datasetCombo->model());
            if (model) {
                model->item(sepRow)->setEnabled(false);
                model->item(sepRow)->setForeground(QColor(m_dark ? "#4a5568" : "#94a3b8"));
            }
            m_comboIndexToDataset[sepRow] = -1;  // not a real dataset
            inSecondary = true;
        }

        m_datasetCombo->addItem((d.category == "secondary" ? "  " : "") + d.name);
        m_comboIndexToDataset[m_datasetCombo->count() - 1] = di;
    }

    m_datasetCombo->blockSignals(false);
}

void Dashboard::populateCountries(const QStringList& countries)
{
    if (m_countryFilter)
        m_countryFilter->setCountries(countries);
}

QStringList Dashboard::activeCountries() const
{
    if (m_countryFilter)
        return m_countryFilter->selectedCountries();
    return {};
}

void Dashboard::setCharts(const QList<QChartView*>& charts)
{
    clearChartGrid();

    int row = 0, col = 0;
    for (int i = 0; i < charts.size(); ++i)
    {
        QChartView* rawView = charts[i];

        // Wrap in a HoverChartView — we cast if possible, else embed as-is
        HoverChartView* hv = qobject_cast<HoverChartView*>(rawView);
        if (!hv) {
            // Fallback: create HoverChartView with the chart
            QChart* c = rawView->chart();
            rawView->setChart(new QChart()); // detach from old
            hv = new HoverChartView(c);
            rawView->deleteLater();
        }
        hv->rebuildPointCache();

        ChartCard* card = new ChartCard(m_chartContainer);
        card->applyTheme(m_dark);

        // Master chart (index 0): wider, spans 2 cols, no type switcher
        bool isMaster = (i == 0);
        card->setTypeSwitcherEnabled(!isMaster);
        card->setChartView(hv);
        card->setMinimumHeight(isMaster ? 320 : 280);

        // Wire expand
        int idx = i;
        connect(card, &ChartCard::expandRequested, [this, idx]() {
            emit chartExpandRequested(idx);
        });

        // Wire type change
        connect(card, &ChartCard::typeChanged, [this, idx](const QString& t) {
            emit chartTypeChangeRequested(idx, t);
        });

        m_cards.append(card);

        if (isMaster) {
            m_gridLayout->addWidget(card, row, 0, 1, 3); // full width
            ++row; col = 0;
        } else {
            m_gridLayout->addWidget(card, row, col);
            if (++col == 3) { col = 0; ++row; }
        }
    }
}

void Dashboard::setKPIs(const QList<KPISummary>& kpis)
{
    clearKPIRow();

    if (kpis.isEmpty()) {
        QLabel* empty = new QLabel("No KPI data available for this dataset");
        empty->setObjectName("kpiPlaceholder");
        empty->setAlignment(Qt::AlignCenter);
        m_kpiLayout->addWidget(empty);
        return;
    }

    for (const KPISummary& kpi : kpis)
    {
        QFrame* card = new QFrame();
        card->setObjectName("kpiCard");
        card->setMinimumWidth(150);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        QString accentHex = kpi.accentColor.name();

        QVBoxLayout* cl = new QVBoxLayout(card);
        cl->setContentsMargins(14, 10, 14, 10);
        cl->setSpacing(4);

        QLabel* cardLabel = new QLabel(kpi.label);
        cardLabel->setObjectName("kpiLabel");
        QFont lf; lf.setPointSize(8);
        cardLabel->setFont(lf);
        cardLabel->setWordWrap(true);

        QLabel* cardValue = new QLabel(kpi.value);
        cardValue->setObjectName("kpiValue");
        QFont vf; vf.setPointSize(18); vf.setBold(true);
        cardValue->setFont(vf);

        QHBoxLayout* bottomRow = new QHBoxLayout();
        bottomRow->setSpacing(6);

        QLabel* unitLabel = new QLabel(kpi.unit);
        unitLabel->setObjectName("kpiUnit");
        QFont uf; uf.setPointSize(7);
        unitLabel->setFont(uf);

        QString trendIcon  = (kpi.trend == "up") ? "+" : (kpi.trend == "down") ? "-" : "~";
        QString trendColor = (kpi.trend == "up") ? "#51cf66"
                           : (kpi.trend == "down") ? "#ff6b6b" : "#868e96";

        QLabel* changeLabel = new QLabel(trendIcon + " " + kpi.changeStr);
        changeLabel->setObjectName("kpiChange");
        QFont cf; cf.setPointSize(8); cf.setBold(true);
        changeLabel->setFont(cf);
        changeLabel->setStyleSheet("color: " + trendColor + ";");

        bottomRow->addWidget(unitLabel, 1);
        bottomRow->addWidget(changeLabel);

        cl->addWidget(cardLabel);
        cl->addWidget(cardValue);
        cl->addLayout(bottomRow);

        card->setStyleSheet(
            "QFrame#kpiCard {"
            "  border-left: 3px solid " + accentHex + ";"
            "  border-radius: 6px;"
            "  background-color: " + (m_dark ? QString("#1a2030") : QString("#ffffff")) + ";"
            "}"
        );

        m_kpiLayout->addWidget(card, 1);
    }
}

void Dashboard::setAIInsight(const QString& text)
{
    if (m_chatPanel) {
        m_chatPanel->appendAIMessage(text);
        m_chatPanel->setAIStatus("Analysis complete — click ⛶ on any chart for the full AI panel");
    }
}

void Dashboard::setLoading(bool loading, const QString& message)
{
    if (loading) {
        m_loadingOverlay->setGeometry(m_scrollArea->geometry());
        m_loadingOverlay->raise();
        m_loadingOverlay->show();
        m_loadingLabel->setText(message.isEmpty() ? "Fetching dataset..." : message);
    } else {
        m_loadingOverlay->hide();
    }
}

void Dashboard::showStatusMessage(const QString& msg, bool isError)
{
    m_statusLabel->setText(msg);
    m_statusLabel->setStyleSheet(
        isError ? "color: #ff6b6b;"
                : (m_dark ? "color: #6b7a94;" : "color: #94a3b8;")
    );
}

// ─────────────────────────────────────────────────────────────────────────────
// Theme
// ─────────────────────────────────────────────────────────────────────────────

void Dashboard::applyTheme(bool dark)
{
    m_dark = dark;
    setStyleSheet(buildStyleSheet(dark));
    m_themeBtn->setText(dark ? "Light Mode" : "Dark Mode");
    m_themeBtn->setChecked(!dark);
    for (ChartCard* card : m_cards)
        card->applyTheme(dark);
    if (m_countryFilter)
        m_countryFilter->applyTheme(dark);
    if (m_chatPanel)
        m_chatPanel->applyTheme(dark);
}

QString Dashboard::buildStyleSheet(bool dark) const
{
    if (dark) {
        return R"(
            QMainWindow, QWidget { background-color: #0f1117; color: #cdd4e0; }

            QFrame#topBar { background-color: #161b27; border-bottom: 1px solid #1e2535; }
            QLabel#titleLabel    { color: #e8eef8; }
            QLabel#subtitleLabel { color: #4a5568; }
            QLabel#selectorLabel { color: #64748b; font-size: 9pt; }

            QComboBox#datasetCombo {
                background-color: #1e2535; color: #c8d0e0;
                border: 1px solid #2c3448; border-radius: 5px;
                padding: 0 10px; font-size: 9pt;
            }
            QComboBox#datasetCombo::drop-down { border: none; width: 18px; }
            QComboBox QAbstractItemView {
                background-color: #1e2535; color: #c8d0e0;
                selection-background-color: #2c3448;
            }

            QPushButton#loadBtn {
                background-color: #2563eb; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 16px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#loadBtn:hover  { background-color: #1d4ed8; }

            QPushButton#refreshBtn {
                background-color: #0f766e; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 16px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#refreshBtn:hover  { background-color: #0d9488; }

            QPushButton#compareBtn {
                background-color: #b45309; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 14px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#compareBtn:hover { background-color: #d97706; }

            QPushButton#themeBtn {
                background-color: #1e2535; color: #94a3b8;
                border: 1px solid #2c3448; border-radius: 5px;
                padding: 0 14px; font-size: 9pt;
            }
            QPushButton#themeBtn:hover   { background-color: #252e44; }
            QPushButton#themeBtn:checked { background-color: #f0c040; color: #1a1a2e; border-color: #f0c040; }

            QFrame#topSep, QFrame#aiSep { background-color: #1e2535; }

            QFrame#kpiFrame { background-color: #131720; border-bottom: 1px solid #1e2535; }
            QLabel#kpiPlaceholder { color: #2d3748; }

            QScrollArea#chartScrollArea, QWidget#chartContainer { background-color: #0f1117; }

            QFrame#loadingOverlay { background-color: rgba(15,17,23,210); }
            QLabel#loadingLabel   { color: #94a3b8; }
            QProgressBar#progressBar {
                background-color: #1e2535; border: none; border-radius: 3px;
            }
            QProgressBar#progressBar::chunk { background-color: #2563eb; border-radius: 3px; }

            QFrame#aiPanel   { background-color: #131720; }
            QLabel#aiTitle   { color: #94a3b8; }
            QPushButton#analyseBtn {
                background-color: #7c3aed; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 14px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#analyseBtn:hover  { background-color: #6d28d9; }
            QLabel#aiStatusLabel { color: #374151; }
            QTextEdit#aiTextEdit {
                background-color: #1a2030; color: #94a3b8;
                border: 1px solid #2c3448; border-radius: 5px; padding: 8px;
            }

            QFrame#statusFrame { background-color: #0b0e16; border-top: 1px solid #1a2030; }
            QLabel#statusLabel  { color: #374151; }
            QLabel#versionLabel { color: #1f2937; }

            QScrollBar:vertical { background: #0f1117; width: 5px; }
            QScrollBar::handle:vertical { background: #2c3448; border-radius: 2px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        )";
    } else {
        return R"(
            QMainWindow, QWidget { background-color: #f4f6fb; color: #1e293b; }

            QFrame#topBar { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }
            QLabel#titleLabel    { color: #0f172a; }
            QLabel#subtitleLabel { color: #94a3b8; }
            QLabel#selectorLabel { color: #64748b; font-size: 9pt; }

            QComboBox#datasetCombo {
                background-color: #f8fafc; color: #1e293b;
                border: 1px solid #cbd5e1; border-radius: 5px;
                padding: 0 10px; font-size: 9pt;
            }
            QComboBox QAbstractItemView {
                background-color: #ffffff; color: #1e293b;
                selection-background-color: #e2e8f0;
            }

            QPushButton#loadBtn {
                background-color: #2563eb; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 16px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#loadBtn:hover  { background-color: #1d4ed8; }

            QPushButton#refreshBtn {
                background-color: #0f766e; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 16px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#refreshBtn:hover  { background-color: #0d9488; }

            QPushButton#compareBtn {
                background-color: #b45309; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 14px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#compareBtn:hover { background-color: #d97706; }

            QPushButton#themeBtn {
                background-color: #f1f5f9; color: #475569;
                border: 1px solid #cbd5e1; border-radius: 5px;
                padding: 0 14px; font-size: 9pt;
            }
            QPushButton#themeBtn:hover   { background-color: #e2e8f0; }
            QPushButton#themeBtn:checked { background-color: #1e293b; color: #e2e8f0; border-color: #1e293b; }

            QFrame#topSep, QFrame#aiSep { background-color: #e2e8f0; }
            QFrame#filterPanel { background-color: #f8fafc; border-bottom: 1px solid #e2e8f0; }
            QLabel#filterLabel { color: #475569; }
            QLabel#filterHint  { color: #94a3b8; }

            QFrame#kpiFrame { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }
            QLabel#kpiPlaceholder { color: #94a3b8; }

            QScrollArea#chartScrollArea, QWidget#chartContainer { background-color: #f4f6fb; }

            QFrame#loadingOverlay { background-color: rgba(244,246,251,210); }
            QLabel#loadingLabel   { color: #475569; }
            QProgressBar#progressBar {
                background-color: #e2e8f0; border: none; border-radius: 3px;
            }
            QProgressBar#progressBar::chunk { background-color: #2563eb; border-radius: 3px; }

            QFrame#aiPanel   { background-color: #ffffff; }
            QLabel#aiTitle   { color: #475569; }
            QPushButton#analyseBtn {
                background-color: #7c3aed; color: #ffffff;
                border: none; border-radius: 5px;
                padding: 0 14px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#analyseBtn:hover { background-color: #6d28d9; }
            QLabel#aiStatusLabel { color: #94a3b8; }
            QTextEdit#aiTextEdit {
                background-color: #f8fafc; color: #475569;
                border: 1px solid #cbd5e1; border-radius: 5px; padding: 8px;
            }

            QFrame#statusFrame { background-color: #ffffff; border-top: 1px solid #e2e8f0; }
            QLabel#statusLabel  { color: #94a3b8; }
            QLabel#versionLabel { color: #cbd5e1; }

            QScrollBar:vertical { background: #f4f6fb; width: 5px; }
            QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 2px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        )";
    }
}

// ─────────────────────────────────────────────────────────────────────────────

void Dashboard::clearChartGrid()
{
    for (ChartCard* card : m_cards) {
        m_gridLayout->removeWidget(card);
        card->deleteLater();
    }
    m_cards.clear();
}

void Dashboard::clearKPIRow()
{
    QLayoutItem* item;
    while ((item = m_kpiLayout->takeAt(0)) != nullptr) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

// ─────────────────────────────────────────────────────────────────────────────

void Dashboard::onLoadClicked()
{
    int comboRow = m_datasetCombo->currentIndex();
    int di = m_comboIndexToDataset.value(comboRow, -1);
    if (di >= 0 && di < m_datasets.size())
        emit datasetRequested(m_datasets[di].id);
}

void Dashboard::onRefreshClicked()
{
    int comboRow = m_datasetCombo->currentIndex();
    int di = m_comboIndexToDataset.value(comboRow, -1);
    if (di >= 0 && di < m_datasets.size())
        emit datasetRefreshRequested(m_datasets[di].id);
}

void Dashboard::onThemeToggled(bool checked)
{
    bool dark = !checked;
    applyTheme(dark);
    emit themeToggled(dark);
}

// onAnalyseClicked is now handled by ChatPanel directly.
