#include "ui/ChatPanel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QLabel>
#include <QComboBox>
#include <QFont>
#include <QSizePolicy>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QDebug>
#include <QTimer>

ChatPanel::ChatPanel(QWidget* parent)
    : QWidget(parent)
    , m_expanded(true)
    , m_dark(true)
{
    buildUI();
    applyTheme(true);
}

void ChatPanel::buildUI()
{
    m_outerLayout = new QVBoxLayout(this);
    m_outerLayout->setContentsMargins(0, 0, 0, 0);
    m_outerLayout->setSpacing(0);

    // ── Header bar (always visible) ──────────────────────────────────────────
    m_headerBar = new QFrame(this);
    m_headerBar->setObjectName("chatHeader");
    m_headerBar->setFixedHeight(44);

    QHBoxLayout* hb = new QHBoxLayout(m_headerBar);
    hb->setContentsMargins(14, 0, 14, 0);
    hb->setSpacing(8);

    m_headerTitle = new QLabel("💬  Chat with AI");
    m_headerTitle->setObjectName("chatHeaderTitle");
    QFont htf; htf.setPointSize(9); htf.setBold(true);
    m_headerTitle->setFont(htf);

    // Model selector
    m_modelCombo = new QComboBox(m_headerBar);
    m_modelCombo->setObjectName("chatModelCombo");
    m_modelCombo->setMinimumHeight(28);
    m_modelCombo->setMinimumWidth(190);
    m_modelCombo->setCursor(Qt::PointingHandCursor);
    m_modelCombo->addItem("Gemini 1.5 Flash (Fast)",   "gemini-1.5-flash");
    m_modelCombo->addItem("Gemini 1.5 Pro (Smart)",    "gemini-1.5-pro");
    m_modelCombo->addItem("Gemini 2.0 Flash (Latest)", "gemini-2.0-flash");
    m_modelCombo->addItem("──── Local (Ollama) ────",  "separator");
    m_modelCombo->addItem("Llama 3 8B",                "ollama:llama3");
    m_modelCombo->addItem("Mistral 7B",                "ollama:mistral");
    m_modelCombo->addItem("Phi-3 Mini",                "ollama:phi3");
    QStandardItemModel* cm = qobject_cast<QStandardItemModel*>(m_modelCombo->model());
    if (cm) {
        cm->item(3)->setEnabled(false);
        cm->item(3)->setForeground(QColor("#6b7280"));
    }

    // One-click action buttons
    m_summariseBtn = new QPushButton("📊  Summarise Data");
    m_summariseBtn->setObjectName("chatSummariseBtn");
    m_summariseBtn->setMinimumHeight(28);
    m_summariseBtn->setCursor(Qt::PointingHandCursor);
    m_summariseBtn->setToolTip("Generate a plain-language summary of the loaded dataset");
    connect(m_summariseBtn, &QPushButton::clicked, this, &ChatPanel::onSummariseClicked);

    m_analyseBtn = new QPushButton("🔍  Analyse Trends");
    m_analyseBtn->setObjectName("chatAnalyseBtn");
    m_analyseBtn->setMinimumHeight(28);
    m_analyseBtn->setCursor(Qt::PointingHandCursor);
    m_analyseBtn->setToolTip("AI analysis of trends, anomalies, and forecasts");
    connect(m_analyseBtn, &QPushButton::clicked, this, &ChatPanel::onAnalyseClicked);

    m_toggleBtn = new QPushButton("▼");
    m_toggleBtn->setObjectName("chatToggleBtn");
    m_toggleBtn->setFixedSize(28, 28);
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    m_toggleBtn->setToolTip("Expand / Collapse chat panel");
    connect(m_toggleBtn, &QPushButton::clicked, this, &ChatPanel::onToggleExpand);

    hb->addWidget(m_headerTitle);
    hb->addSpacing(4);
    hb->addWidget(m_modelCombo);
    hb->addSpacing(4);
    hb->addWidget(m_summariseBtn);
    hb->addWidget(m_analyseBtn);
    hb->addStretch();
    hb->addWidget(m_toggleBtn);

    m_outerLayout->addWidget(m_headerBar);

    // ── Expandable body ──────────────────────────────────────────────────────
    m_body = new QFrame(this);
    m_body->setObjectName("chatBody");

    m_bodyLayout = new QVBoxLayout(m_body);
    m_bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_bodyLayout->setSpacing(0);

    // Bubble scroll area
    m_scrollArea = new QScrollArea(m_body);
    m_scrollArea->setObjectName("chatScrollArea");
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_bubbleWidget = new QWidget();
    m_bubbleWidget->setObjectName("chatBubbleWidget");
    m_bubbleLayout = new QVBoxLayout(m_bubbleWidget);
    m_bubbleLayout->setContentsMargins(14, 10, 14, 10);
    m_bubbleLayout->setSpacing(8);
    m_bubbleLayout->addStretch(1);  // push messages to top, then fill down

    m_scrollArea->setWidget(m_bubbleWidget);
    m_bodyLayout->addWidget(m_scrollArea, 1);

    // Status / thinking indicator
    m_statusLabel = new QLabel();
    m_statusLabel->setObjectName("chatStatusLabel");
    QFont sf; sf.setPointSize(8); sf.setItalic(true);
    m_statusLabel->setFont(sf);
    m_statusLabel->setContentsMargins(14, 2, 14, 2);
    m_statusLabel->hide();
    m_bodyLayout->addWidget(m_statusLabel);

    // Input row
    m_inputRow = new QFrame(m_body);
    m_inputRow->setObjectName("chatInputRow");
    m_inputRow->setFixedHeight(48);

    QHBoxLayout* ir = new QHBoxLayout(m_inputRow);
    ir->setContentsMargins(14, 8, 14, 8);
    ir->setSpacing(8);

    m_inputLine = new QLineEdit(m_inputRow);
    m_inputLine->setObjectName("chatInputLine");
    m_inputLine->setPlaceholderText("Ask anything about the data… (e.g. \"Which energy source grew fastest?\" )");
    m_inputLine->setMinimumHeight(30);
    connect(m_inputLine, &QLineEdit::returnPressed, this, &ChatPanel::onSendClicked);

    m_sendBtn = new QPushButton("Send ↵");
    m_sendBtn->setObjectName("chatSendBtn");
    m_sendBtn->setMinimumHeight(30);
    m_sendBtn->setMinimumWidth(80);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    connect(m_sendBtn, &QPushButton::clicked, this, &ChatPanel::onSendClicked);

    ir->addWidget(m_inputLine, 1);
    ir->addWidget(m_sendBtn);

    m_bodyLayout->addWidget(m_inputRow);
    m_outerLayout->addWidget(m_body, 1);

    // Initial welcome bubble
    appendBubble("👋  Hi! I'm your Energy Insight Matrix AI assistant. Load a dataset, then ask me anything — or use the quick-action buttons above.", false);

    setMinimumHeight(44);
    setMaximumHeight(340);
}

// ─────────────────────────────────────────────────────────────────────────────
// Public API
// ─────────────────────────────────────────────────────────────────────────────

void ChatPanel::setDatasetContext(const Dataset& dataset, const DataRows& rows)
{
    m_dataset = dataset;
    m_rows    = rows;
}

void ChatPanel::appendAIMessage(const QString& text)
{
    appendBubble(text, false);
    m_statusLabel->hide();
}

void ChatPanel::setAIStatus(const QString& status)
{
    m_statusLabel->setText("🤖  " + status);
    m_statusLabel->show();
}

QString ChatPanel::selectedModel() const
{
    return m_modelCombo->currentData().toString();
}

// ─────────────────────────────────────────────────────────────────────────────
// Slots
// ─────────────────────────────────────────────────────────────────────────────

void ChatPanel::onSendClicked()
{
    QString text = m_inputLine->text().trimmed();
    if (text.isEmpty()) return;
    m_inputLine->clear();
    appendBubble(text, true);
    setAIStatus("Thinking…");

    // Build context summary for the AI (first 30 rows for brevity)
    QString ctx;
    if (m_dataset.isValid()) {
        ctx = "Dataset: " + m_dataset.name + ". Columns: ";
        for (auto it = m_dataset.columns.begin(); it != m_dataset.columns.end(); ++it)
            ctx += it.value() + ", ";
        ctx += ". ";
        int limit = qMin(m_rows.size(), 30);
        ctx += "Sample data (" + QString::number(limit) + " rows): ";
        for (int i = 0; i < limit; ++i) {
            const DataRow& row = m_rows[i];
            ctx += "[";
            for (auto it = row.begin(); it != row.end(); ++it)
                ctx += it.key() + "=" + it.value() + " ";
            ctx += "] ";
        }
    }

    emit messageSent(text, selectedModel(), ctx);
}

void ChatPanel::onSummariseClicked()
{
    if (!m_dataset.isValid()) {
        appendBubble("⚠️  Please load a dataset first.", false);
        return;
    }
    appendBubble("📊 Summarise this dataset for me.", true);
    setAIStatus("Generating summary…");
    emit summariseRequested(selectedModel());
}

void ChatPanel::onAnalyseClicked()
{
    if (!m_dataset.isValid()) {
        appendBubble("⚠️  Please load a dataset first.", false);
        return;
    }
    appendBubble("🔍 Analyse the trends and key insights in this dataset.", true);
    setAIStatus("Analysing trends…");
    emit analyseRequested(selectedModel());
}

void ChatPanel::onToggleExpand()
{
    m_expanded = !m_expanded;
    m_body->setVisible(m_expanded);
    m_toggleBtn->setText(m_expanded ? "▼" : "▲");
    setMaximumHeight(m_expanded ? 340 : 44);
    setMinimumHeight(44);
    // Let parent relayout
    if (parentWidget()) parentWidget()->update();
}

// ─────────────────────────────────────────────────────────────────────────────
// Bubble builder
// ─────────────────────────────────────────────────────────────────────────────

void ChatPanel::appendBubble(const QString& text, bool isUser)
{
    // Outer row (for alignment)
    QWidget* row = new QWidget(m_bubbleWidget);
    QHBoxLayout* rl = new QHBoxLayout(row);
    rl->setContentsMargins(0, 0, 0, 0);
    rl->setSpacing(0);

    // Bubble label
    QLabel* bubble = new QLabel(text, row);
    bubble->setWordWrap(true);
    bubble->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bubble->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    bubble->setMaximumWidth(560);

    QFont bf; bf.setPointSize(9);
    bubble->setFont(bf);

    if (isUser) {
        bubble->setObjectName("chatBubbleUser");
        rl->addStretch(1);
        rl->addWidget(bubble);
    } else {
        bubble->setObjectName("chatBubbleAI");
        rl->addWidget(bubble);
        rl->addStretch(1);
    }

    // Insert before the trailing stretch (which is at index 0 in an empty layout)
    int count = m_bubbleLayout->count();
    m_bubbleLayout->insertWidget(count > 0 ? count - 1 : 0, row);

    // Re-apply theme colors for this bubble
    if (isUser) {
        bubble->setStyleSheet(
            m_dark
            ? "QLabel{background:#2563eb;color:#fff;border-radius:12px;padding:8px 12px;}"
            : "QLabel{background:#2563eb;color:#fff;border-radius:12px;padding:8px 12px;}"
        );
    } else {
        bubble->setStyleSheet(
            m_dark
            ? "QLabel{background:#1e2535;color:#c8d8f0;border-radius:12px;padding:8px 12px;border:1px solid #2c3448;}"
            : "QLabel{background:#f1f5f9;color:#1e293b;border-radius:12px;padding:8px 12px;border:1px solid #e2e8f0;}"
        );
    }

    scrollToBottom();
}

void ChatPanel::scrollToBottom()
{
    QTimer::singleShot(50, [this]() {
        m_scrollArea->verticalScrollBar()->setValue(
            m_scrollArea->verticalScrollBar()->maximum());
    });
}

// ─────────────────────────────────────────────────────────────────────────────
// Theme
// ─────────────────────────────────────────────────────────────────────────────

void ChatPanel::applyTheme(bool dark)
{
    m_dark = dark;
    setStyleSheet(buildStyleSheet(dark));
}

QString ChatPanel::buildStyleSheet(bool dark) const
{
    if (dark) {
        return R"(
            QFrame#chatHeader {
                background-color: #131720;
                border-top: 1px solid #1e2535;
                border-bottom: 1px solid #1a2030;
            }
            QLabel#chatHeaderTitle { color: #94a3b8; }

            QComboBox#chatModelCombo {
                background-color: #1e2535; color: #c8d0e0;
                border: 1px solid #2c3448; border-radius: 5px;
                padding: 0 8px; font-size: 8pt;
            }
            QComboBox#chatModelCombo::drop-down { border: none; width: 16px; }
            QComboBox QAbstractItemView {
                background-color: #1e2535; color: #c8d0e0;
                selection-background-color: #2c3448;
            }

            QPushButton#chatSummariseBtn {
                background-color: #0f766e; color: #fff;
                border: none; border-radius: 5px;
                padding: 0 12px; font-size: 8pt; font-weight: bold;
            }
            QPushButton#chatSummariseBtn:hover { background-color: #0d9488; }

            QPushButton#chatAnalyseBtn {
                background-color: #7c3aed; color: #fff;
                border: none; border-radius: 5px;
                padding: 0 12px; font-size: 8pt; font-weight: bold;
            }
            QPushButton#chatAnalyseBtn:hover { background-color: #6d28d9; }

            QPushButton#chatToggleBtn {
                background-color: #1e2535; color: #64748b;
                border: 1px solid #2c3448; border-radius: 5px;
                font-size: 9pt;
            }
            QPushButton#chatToggleBtn:hover { background-color: #252e44; }

            QFrame#chatBody { background-color: #0f1117; }
            QScrollArea#chatScrollArea, QWidget#chatBubbleWidget {
                background-color: #0f1117;
            }
            QLabel#chatStatusLabel { color: #4a5568; padding-left: 4px; }

            QFrame#chatInputRow { background-color: #131720; border-top: 1px solid #1e2535; }
            QLineEdit#chatInputLine {
                background-color: #1e2535; color: #c8d0e0;
                border: 1px solid #2c3448; border-radius: 6px;
                padding: 0 10px; font-size: 9pt;
            }
            QLineEdit#chatInputLine:focus { border-color: #3b82f6; }

            QPushButton#chatSendBtn {
                background-color: #2563eb; color: #fff;
                border: none; border-radius: 6px;
                padding: 0 14px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#chatSendBtn:hover { background-color: #1d4ed8; }

            QScrollBar:vertical { background: #0f1117; width: 4px; }
            QScrollBar::handle:vertical { background: #2c3448; border-radius: 2px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        )";
    } else {
        return R"(
            QFrame#chatHeader {
                background-color: #ffffff;
                border-top: 1px solid #e2e8f0;
                border-bottom: 1px solid #f1f5f9;
            }
            QLabel#chatHeaderTitle { color: #475569; }

            QComboBox#chatModelCombo {
                background-color: #f8fafc; color: #1e293b;
                border: 1px solid #cbd5e1; border-radius: 5px;
                padding: 0 8px; font-size: 8pt;
            }
            QComboBox QAbstractItemView {
                background-color: #ffffff; color: #1e293b;
                selection-background-color: #e2e8f0;
            }

            QPushButton#chatSummariseBtn {
                background-color: #0f766e; color: #fff;
                border: none; border-radius: 5px;
                padding: 0 12px; font-size: 8pt; font-weight: bold;
            }
            QPushButton#chatSummariseBtn:hover { background-color: #0d9488; }

            QPushButton#chatAnalyseBtn {
                background-color: #7c3aed; color: #fff;
                border: none; border-radius: 5px;
                padding: 0 12px; font-size: 8pt; font-weight: bold;
            }
            QPushButton#chatAnalyseBtn:hover { background-color: #6d28d9; }

            QPushButton#chatToggleBtn {
                background-color: #f1f5f9; color: #64748b;
                border: 1px solid #cbd5e1; border-radius: 5px;
                font-size: 9pt;
            }
            QPushButton#chatToggleBtn:hover { background-color: #e2e8f0; }

            QFrame#chatBody { background-color: #f8fafc; }
            QScrollArea#chatScrollArea, QWidget#chatBubbleWidget {
                background-color: #f8fafc;
            }
            QLabel#chatStatusLabel { color: #94a3b8; padding-left: 4px; }

            QFrame#chatInputRow { background-color: #ffffff; border-top: 1px solid #e2e8f0; }
            QLineEdit#chatInputLine {
                background-color: #f1f5f9; color: #1e293b;
                border: 1px solid #cbd5e1; border-radius: 6px;
                padding: 0 10px; font-size: 9pt;
            }
            QLineEdit#chatInputLine:focus { border-color: #3b82f6; }

            QPushButton#chatSendBtn {
                background-color: #2563eb; color: #fff;
                border: none; border-radius: 6px;
                padding: 0 14px; font-size: 9pt; font-weight: bold;
            }
            QPushButton#chatSendBtn:hover { background-color: #1d4ed8; }

            QScrollBar:vertical { background: #f4f6fb; width: 4px; }
            QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 2px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        )";
    }
}
