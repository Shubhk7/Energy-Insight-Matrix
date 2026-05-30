#pragma once

#include "data/DataModels.h"
#include "ui/HoverChartView.h"
#include <QWidget>

class QLabel;
class QPushButton;
class QVBoxLayout;
class QHBoxLayout;
class QTextEdit;
class QComboBox;
class QFrame;

// ─────────────────────────────────────────────────────────────────────────────
// DetailView
//
// Full-screen page shown when the user clicks any mini chart.
// Layout:
//   ┌─ top bar (back, title, meta) ─────────────────────────────────────────┐
//   │  ┌─ chart area (HoverChartView, fills space) ─┐ ┌─ AI sidebar ──────┐ │
//   │  │                                             │ │ model selector    │ │
//   │  │                                             │ │ analyse btn       │ │
//   │  │                                             │ │ insight text      │ │
//   │  └─────────────────────────────────────────────┘ └───────────────────┘ │
//   └───────────────────────────────────────────────────────────────────────┘
// ─────────────────────────────────────────────────────────────────────────────
class DetailView : public QWidget
{
    Q_OBJECT

public:
    explicit DetailView(QWidget* parent = nullptr);

    void setDataset(const Dataset& dataset);
    void setChart(HoverChartView* chart);    // takes ownership of the view
    void setInsight(const QString& text);
    void setAIStatus(const QString& status);
    void applyTheme(bool dark);

    QString selectedModel() const;   // returns model id string

signals:
    void backPressed();
    void insightRequested(QString datasetId, QString modelId);

private slots:
    void onAnalyseClicked();

private:
    void buildUI();
    QString buildStyleSheet(bool dark) const;

    QVBoxLayout*    m_layout         = nullptr;

    // Top bar
    QFrame*         m_topBar         = nullptr;
    QPushButton*    m_backBtn        = nullptr;
    QLabel*         m_titleLabel     = nullptr;
    QLabel*         m_metaLabel      = nullptr;

    // Body: chart + AI sidebar
    QFrame*         m_body           = nullptr;
    QHBoxLayout*    m_bodyLayout     = nullptr;

    // Chart pane
    QFrame*         m_chartPane      = nullptr;
    QVBoxLayout*    m_chartLayout    = nullptr;
    HoverChartView* m_chartView      = nullptr;

    // AI sidebar
    QFrame*         m_aiSidebar      = nullptr;
    QLabel*         m_aiTitle        = nullptr;
    QComboBox*      m_modelCombo     = nullptr;
    QPushButton*    m_analyseBtn     = nullptr;
    QLabel*         m_aiStatusLabel  = nullptr;
    QTextEdit*      m_insightText    = nullptr;

    Dataset         m_dataset;
    bool            m_dark           = true;
};
