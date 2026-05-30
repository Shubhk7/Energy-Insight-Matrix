#include "ui/DetailView.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QFrame>
#include <QFont>
#include <QSizePolicy>
#include <QStandardItemModel>
#include <QDebug>

DetailView::DetailView(QWidget* parent)
    : QWidget(parent)
    , m_dark(true)
{
    buildUI();
    applyTheme(true);
}

void DetailView::buildUI()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    // ── Top bar ──────────────────────────────────────────────────────────────
    m_topBar = new QFrame(this);
    m_topBar->setObjectName("dvTopBar");
    m_topBar->setFixedHeight(56);

    QHBoxLayout* hb = new QHBoxLayout(m_topBar);
    hb->setContentsMargins(20, 0, 20, 0);
    hb->setSpacing(14);

    m_backBtn = new QPushButton("← Back to Dashboard");
    m_backBtn->setObjectName("dvBackBtn");
    m_backBtn->setMinimumHeight(32);
    m_backBtn->setMinimumWidth(160);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    connect(m_backBtn, &QPushButton::clicked, this, &DetailView::backPressed);

    m_titleLabel = new QLabel("Detail View");
    m_titleLabel->setObjectName("dvTitle");
    QFont tf; tf.setPointSize(13); tf.setBold(true);
    m_titleLabel->setFont(tf);

    m_metaLabel = new QLabel();
    m_metaLabel->setObjectName("dvMeta");
    QFont mf; mf.setPointSize(8);
    m_metaLabel->setFont(mf);

    hb->addWidget(m_backBtn);
    hb->addSpacing(8);
    hb->addWidget(m_titleLabel);
    hb->addWidget(m_metaLabel, 1);

    m_layout->addWidget(m_topBar);

    // ── Separator ────────────────────────────────────────────────────────────
    QFrame* sep = new QFrame(this);
    sep->setObjectName("dvSep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    m_layout->addWidget(sep);

    // ── Body (chart + AI sidebar) ────────────────────────────────────────────
    m_body = new QFrame(this);
    m_body->setObjectName("dvBody");
    m_bodyLayout = new QHBoxLayout(m_body);
    m_bodyLayout->setContentsMargins(16, 16, 16, 16);
    m_bodyLayout->setSpacing(16);

    // ── Chart pane ───────────────────────────────────────────────────────────
    m_chartPane = new QFrame(m_body);
    m_chartPane->setObjectName("dvChartPane");
    m_chartLayout = new QVBoxLayout(m_chartPane);
    m_chartLayout->setContentsMargins(0, 0, 0, 0);
    m_chartLayout->setSpacing(0);
    // Placeholder until setChart() is called
    m_chartLayout->addStretch(1);

    m_bodyLayout->addWidget(m_chartPane, 3);   // chart gets 3x the width

    // ── AI Sidebar ───────────────────────────────────────────────────────────
    m_aiSidebar = new QFrame(m_body);
    m_aiSidebar->setObjectName("dvAISidebar");
    m_aiSidebar->setFixedWidth(280);

    QVBoxLayout* sideLayout = new QVBoxLayout(m_aiSidebar);
    sideLayout->setContentsMargins(14, 14, 14, 14);
    sideLayout->setSpacing(10);

    m_aiTitle = new QLabel("🤖  AI Insight");
    m_aiTitle->setObjectName("dvAITitle");
    QFont atf; atf.setPointSize(11); atf.setBold(true);
    m_aiTitle->setFont(atf);

    // Model selector
    QLabel* modelLabel = new QLabel("AI Model");
    modelLabel->setObjectName("dvModelLabel");
    QFont mlf; mlf.setPointSize(8);
    modelLabel->setFont(mlf);

    m_modelCombo = new QComboBox(m_aiSidebar);
    m_modelCombo->setObjectName("dvModelCombo");
    m_modelCombo->setMinimumHeight(32);
    m_modelCombo->setCursor(Qt::PointingHandCursor);
    // Online models
    m_modelCombo->addItem("Gemini 1.5 Flash (Fast)",    "gemini-1.5-flash");
    m_modelCombo->addItem("Gemini 1.5 Pro (Smart)",     "gemini-1.5-pro");
    m_modelCombo->addItem("Gemini 2.0 Flash (Latest)",  "gemini-2.0-flash");
    // Local models
    m_modelCombo->addItem("──── Local (Ollama) ────",  "separator");
    m_modelCombo->addItem("Llama 3 8B",                 "ollama:llama3");
    m_modelCombo->addItem("Mistral 7B",                 "ollama:mistral");
    m_modelCombo->addItem("Phi-3 Mini",                 "ollama:phi3");
    // Disable separator row
    QStandardItemModel* comboModel =
        qobject_cast<QStandardItemModel*>(m_modelCombo->model());
    if (comboModel) {
        comboModel->item(3)->setEnabled(false);
        comboModel->item(3)->setForeground(QColor("#6b7280"));
    }

    m_analyseBtn = new QPushButton("Analyse with AI");
    m_analyseBtn->setObjectName("dvAnalyseBtn");
    m_analyseBtn->setMinimumHeight(36);
    m_analyseBtn->setCursor(Qt::PointingHandCursor);
    connect(m_analyseBtn, &QPushButton::clicked, this, &DetailView::onAnalyseClicked);

    m_aiStatusLabel = new QLabel("Ready");
    m_aiStatusLabel->setObjectName("dvAIStatus");
    QFont slf; slf.setPointSize(8);
    m_aiStatusLabel->setFont(slf);

    m_insightText = new QTextEdit(m_aiSidebar);
    m_insightText->setObjectName("dvInsightText");
    m_insightText->setReadOnly(true);
    m_insightText->setPlaceholderText("Select an AI model and click\n'Analyse with AI' to generate\ninsights for this dataset…");
    QFont itf; itf.setPointSize(9);
    m_insightText->setFont(itf);

    sideLayout->addWidget(m_aiTitle);
    sideLayout->addWidget(modelLabel);
    sideLayout->addWidget(m_modelCombo);
    sideLayout->addWidget(m_analyseBtn);
    sideLayout->addWidget(m_aiStatusLabel);
    sideLayout->addWidget(m_insightText, 1);

    m_bodyLayout->addWidget(m_aiSidebar, 0);

    m_layout->addWidget(m_body, 1);
}

// ─────────────────────────────────────────────────────────────────────────────
// Public API
// ─────────────────────────────────────────────────────────────────────────────

void DetailView::setDataset(const Dataset& dataset)
{
    m_dataset = dataset;
    m_titleLabel->setText(dataset.name);
    m_metaLabel->setText(
        dataset.description + "  ·  " + dataset.units
        + "  ·  " + QString::number(dataset.timeStart)
        + "–" + QString::number(dataset.timeEnd)
    );
}

void DetailView::setChart(HoverChartView* chart)
{
    // Clear old chart / placeholder from chart pane
    while (m_chartLayout->count() > 0) {
        QLayoutItem* item = m_chartLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    m_chartView = chart;
    if (chart) {
        chart->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        chart->setMinimumHeight(460);
        chart->setDark(m_dark);
        m_chartLayout->addWidget(chart, 1);
    }
}

void DetailView::setInsight(const QString& text)
{
    m_insightText->setPlainText(text);
    m_aiStatusLabel->setText("Analysis complete");
}

void DetailView::setAIStatus(const QString& status)
{
    m_aiStatusLabel->setText(status);
}

QString DetailView::selectedModel() const
{
    return m_modelCombo->currentData().toString();
}

// ─────────────────────────────────────────────────────────────────────────────
// Slots
// ─────────────────────────────────────────────────────────────────────────────

void DetailView::onAnalyseClicked()
{
    QString model = selectedModel();
    if (model == "separator" || model.isEmpty()) return;
    m_aiStatusLabel->setText("Contacting " + m_modelCombo->currentText() + "…");
    m_insightText->setPlainText("Generating insight…");
    emit insightRequested(m_dataset.id, model);
}

// ─────────────────────────────────────────────────────────────────────────────
// Theme
// ─────────────────────────────────────────────────────────────────────────────

void DetailView::applyTheme(bool dark)
{
    m_dark = dark;
    if (m_chartView) m_chartView->setDark(dark);
    setStyleSheet(buildStyleSheet(dark));
}

QString DetailView::buildStyleSheet(bool dark) const
{
    if (dark) {
        return R"(
            QWidget { background-color: #0f1117; color: #cdd4e0; }
            QFrame#dvTopBar  { background-color: #161b27; border-bottom: 1px solid #1e2535; }
            QFrame#dvSep     { background-color: #1e2535; }
            QFrame#dvBody    { background-color: #0f1117; }
            QFrame#dvChartPane { background-color: #0f1117; }

            QLabel#dvTitle  { color: #e8eef8; }
            QLabel#dvMeta   { color: #5c6880; }

            QPushButton#dvBackBtn {
                background-color: #1e2535; color: #94a3b8;
                border: 1px solid #2c3448; border-radius: 5px; padding: 0 14px;
            }
            QPushButton#dvBackBtn:hover { background-color: #252e44; color: #c8d0e0; }

            QFrame#dvAISidebar {
                background-color: #131720;
                border: 1px solid #1e2535;
                border-radius: 10px;
            }
            QLabel#dvAITitle    { color: #a78bfa; }
            QLabel#dvModelLabel { color: #6b7280; }
            QLabel#dvAIStatus   { color: #374151; font-size: 8pt; }

            QComboBox#dvModelCombo {
                background-color: #1e2535; color: #c8d0e0;
                border: 1px solid #2c3448; border-radius: 5px; padding: 0 10px;
            }
            QComboBox#dvModelCombo::drop-down { border: none; width: 18px; }
            QComboBox QAbstractItemView {
                background-color: #1e2535; color: #c8d0e0;
                selection-background-color: #2c3448;
            }

            QPushButton#dvAnalyseBtn {
                background-color: #7c3aed; color: #ffffff;
                border: none; border-radius: 5px;
                font-weight: bold; font-size: 9pt;
            }
            QPushButton#dvAnalyseBtn:hover  { background-color: #6d28d9; }
            QPushButton#dvAnalyseBtn:pressed { background-color: #5b21b6; }

            QTextEdit#dvInsightText {
                background-color: #1a2030; color: #94a3b8;
                border: 1px solid #2c3448; border-radius: 6px; padding: 8px;
            }
        )";
    } else {
        return R"(
            QWidget { background-color: #f4f6fb; color: #1e293b; }
            QFrame#dvTopBar  { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }
            QFrame#dvSep     { background-color: #e2e8f0; }
            QFrame#dvBody    { background-color: #f4f6fb; }
            QFrame#dvChartPane { background-color: #f4f6fb; }

            QLabel#dvTitle  { color: #0f172a; }
            QLabel#dvMeta   { color: #94a3b8; }

            QPushButton#dvBackBtn {
                background-color: #f1f5f9; color: #475569;
                border: 1px solid #cbd5e1; border-radius: 5px; padding: 0 14px;
            }
            QPushButton#dvBackBtn:hover { background-color: #e2e8f0; }

            QFrame#dvAISidebar {
                background-color: #ffffff;
                border: 1px solid #e2e8f0;
                border-radius: 10px;
            }
            QLabel#dvAITitle    { color: #7c3aed; }
            QLabel#dvModelLabel { color: #94a3b8; }
            QLabel#dvAIStatus   { color: #94a3b8; font-size: 8pt; }

            QComboBox#dvModelCombo {
                background-color: #f8fafc; color: #1e293b;
                border: 1px solid #cbd5e1; border-radius: 5px; padding: 0 10px;
            }
            QComboBox QAbstractItemView {
                background-color: #ffffff; color: #1e293b;
                selection-background-color: #e2e8f0;
            }

            QPushButton#dvAnalyseBtn {
                background-color: #7c3aed; color: #ffffff;
                border: none; border-radius: 5px;
                font-weight: bold; font-size: 9pt;
            }
            QPushButton#dvAnalyseBtn:hover { background-color: #6d28d9; }

            QTextEdit#dvInsightText {
                background-color: #f8fafc; color: #475569;
                border: 1px solid #cbd5e1; border-radius: 6px; padding: 8px;
            }
        )";
    }
}
