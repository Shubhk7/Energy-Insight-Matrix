#pragma once

#include "data/DataModels.h"
#include "ui/ChartCard.h"
#include "ui/CountryFilterWidget.h"
#include "ui/ChatPanel.h"
#include <QMainWindow>
#include <QList>
#include <QtCharts/QChartView>

class QVBoxLayout;
class QHBoxLayout;
class QGridLayout;
class QScrollArea;
class QPushButton;
class QComboBox;
class QLabel;
class QFrame;
class QProgressBar;

#include <QMap>

class Dashboard : public QMainWindow
{
    Q_OBJECT

public:
    explicit Dashboard(QWidget* parent = nullptr);
    ~Dashboard() override = default;

    void populateDatasetList(const QList<Dataset>& datasets);
    void populateCountries(const QStringList& countries);
    QStringList activeCountries() const;  // empty = all
    // Sets charts — index 0 = master overview, 1..N = per-series cards
    void setCharts(const QList<QChartView*>& charts);
    void setKPIs(const QList<KPISummary>& kpis);
    void setAIInsight(const QString& text);
    void setLoading(bool loading, const QString& message = {});
    void showStatusMessage(const QString& msg, bool isError = false);
    void applyTheme(bool dark);
    bool isDark() const { return m_dark; }
    ChatPanel* chatPanel() const { return m_chatPanel; }

signals:
    void datasetRequested(QString datasetId);
    void datasetRefreshRequested(QString datasetId);
    void themeToggled(bool dark);
    void aiInsightRequested(QString datasetId);
    // Emitted when user clicks expand on a mini card (index into m_cards)
    void chartExpandRequested(int chartIndex);
    // Emitted when user changes chart type on a card
    void chartTypeChangeRequested(int chartIndex, QString newType);
    // Compare two datasets
    void compareRequested();
    void countryFilterChanged(QStringList countries);

private slots:
    void onLoadClicked();
    void onRefreshClicked();
    void onThemeToggled(bool checked);

private:
    void buildTopBar();
    void buildKPIRow();
    void buildChartGrid();
    void buildChatPanel();
    void buildStatusBar();
    void clearChartGrid();
    void clearKPIRow();
    QString buildStyleSheet(bool dark) const;

    bool m_dark = true;

    QWidget*      m_central        = nullptr;
    QVBoxLayout*  m_mainLayout     = nullptr;

    // Top bar
    QFrame*       m_topBar         = nullptr;
    QLabel*       m_titleLabel     = nullptr;
    QLabel*       m_subtitleLabel  = nullptr;
    QComboBox*    m_datasetCombo   = nullptr;
    QPushButton*  m_loadBtn        = nullptr;
    QPushButton*  m_refreshBtn     = nullptr;
    QPushButton*  m_compareBtn     = nullptr;
    QPushButton*  m_themeBtn       = nullptr;

    // KPI row
    QFrame*       m_kpiFrame       = nullptr;
    QHBoxLayout*  m_kpiLayout      = nullptr;

    // Chart grid
    QScrollArea*  m_scrollArea     = nullptr;
    QWidget*      m_chartContainer = nullptr;
    QGridLayout*  m_gridLayout     = nullptr;
    QList<ChartCard*> m_cards;         // new: ChartCard wrappers

    // Loading overlay
    QFrame*       m_loadingOverlay = nullptr;
    QLabel*       m_loadingLabel   = nullptr;
    QProgressBar* m_progressBar    = nullptr;

    // Chat panel (replaces old AI quick-analysis strip)
    ChatPanel*    m_chatPanel       = nullptr;

    // Status bar
    QLabel*       m_statusLabel    = nullptr;

    QList<Dataset> m_datasets;
    QMap<int,int>  m_comboIndexToDataset;  // comboBox row → m_datasets index (-1=separator)
    CountryFilterWidget* m_countryFilter = nullptr;
};
