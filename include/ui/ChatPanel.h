#pragma once

#include "data/DataModels.h"
#include <QWidget>
#include <QList>

class QVBoxLayout;
class QHBoxLayout;
class QScrollArea;
class QTextEdit;
class QLineEdit;
class QPushButton;
class QFrame;
class QLabel;
class QComboBox;

// ─────────────────────────────────────────────────────────────────────────────
// ChatPanel
//
// A full chat-with-AI panel that sits at the bottom of the Dashboard.
// It supports:
//   • Free-form conversational messaging (user types, AI replies inline)
//   • "Summarise Data" button  — one-click summary of the current dataset
//   • "Analyse Trends" button  — one-click trend analysis
//   • Model selector (same models as DetailView)
//   • Expand/collapse toggle (collapsed = 44 px strip, expanded = 340 px)
// ─────────────────────────────────────────────────────────────────────────────
class ChatPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ChatPanel(QWidget* parent = nullptr);

    // Called by main.cpp after AI responds
    void appendAIMessage(const QString& text);
    void setAIStatus(const QString& status);

    // Called by Dashboard to give the panel context about the loaded dataset
    void setDatasetContext(const Dataset& dataset, const DataRows& rows);

    void applyTheme(bool dark);
    bool isExpanded() const { return m_expanded; }
    QString selectedModel() const;

signals:
    // Emitted when user sends a free-form message
    void messageSent(QString userMessage, QString modelId, QString context);
    // Emitted for one-click actions
    void summariseRequested(QString modelId);
    void analyseRequested(QString modelId);

private slots:
    void onSendClicked();
    void onToggleExpand();
    void onSummariseClicked();
    void onAnalyseClicked();

private:
    void buildUI();
    void appendBubble(const QString& text, bool isUser);
    void scrollToBottom();
    QString buildStyleSheet(bool dark) const;

    bool    m_expanded  = true;
    bool    m_dark      = true;

    Dataset  m_dataset;
    DataRows m_rows;

    // Outer frame
    QVBoxLayout* m_outerLayout   = nullptr;

    // Header bar (always visible)
    QFrame*      m_headerBar     = nullptr;
    QLabel*      m_headerTitle   = nullptr;
    QComboBox*   m_modelCombo    = nullptr;
    QPushButton* m_summariseBtn  = nullptr;
    QPushButton* m_analyseBtn    = nullptr;
    QPushButton* m_toggleBtn     = nullptr;

    // Expandable body
    QFrame*      m_body          = nullptr;
    QVBoxLayout* m_bodyLayout    = nullptr;

    // Chat scroll area + bubble container
    QScrollArea* m_scrollArea    = nullptr;
    QWidget*     m_bubbleWidget  = nullptr;
    QVBoxLayout* m_bubbleLayout  = nullptr;

    // Status label
    QLabel*      m_statusLabel   = nullptr;

    // Input row
    QFrame*      m_inputRow      = nullptr;
    QLineEdit*   m_inputLine     = nullptr;
    QPushButton* m_sendBtn       = nullptr;
};
