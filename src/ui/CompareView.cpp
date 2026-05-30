#include "ui/CompareView.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QFrame>
#include <QFont>
#include <QSizePolicy>
#include <QStandardItemModel>

CompareView::CompareView(QWidget* parent)
    : QWidget(parent)
    , m_dark(true)
{
    buildUI();
    applyTheme(true);
}

void CompareView::buildUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // ── Top bar ──────────────────────────────────────────────────────────────
    m_topBar = new QFrame(this);
    m_topBar->setObjectName("cvTopBar");
    m_topBar->setFixedHeight(56);

    QHBoxLayout* hb = new QHBoxLayout(m_topBar);
    hb->setContentsMargins(20, 0, 20, 0);
    hb->setSpacing(14);

    m_backBtn = new QPushButton("← Back to Dashboard");
    m_backBtn->setObjectName("cvBackBtn");
    m_backBtn->setMinimumHeight(32);
    m_backBtn->setMinimumWidth(160);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    connect(m_backBtn, &QPushButton::clicked, this, &CompareView::backPressed);

    QLabel* title = new QLabel("Compare Datasets");
    title->setObjectName("cvTitle");
    QFont tf; tf.setPointSize(13); tf.setBold(true);
    title->setFont(tf);

    QLabel* sub = new QLabel("Select two datasets to view side-by-side");
    sub->setObjectName("cvSubtitle");
    QFont sf; sf.setPointSize(9);
    sub->setFont(sf);

    hb->addWidget(m_backBtn);
    hb->addSpacing(8);
    hb->addWidget(title);
    hb->addWidget(sub, 1);

    m_mainLayout->addWidget(m_topBar);

    QFrame* sep = new QFrame(this);
    sep->setObjectName("cvSep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    m_mainLayout->addWidget(sep);

    // ── Body: two panes side by side ─────────────────────────────────────────
    QFrame* body = new QFrame(this);
    body->setObjectName("cvBody");
    QHBoxLayout* bodyLay = new QHBoxLayout(body);
    bodyLay->setContentsMargins(16, 16, 16, 16);
    bodyLay->setSpacing(16);

    m_leftPane  = new QFrame(body);
    m_leftPane->setObjectName("cvPane");
    m_leftLayout = new QVBoxLayout(m_leftPane);
    m_leftLayout->setContentsMargins(0, 0, 0, 0);
    m_leftLayout->setSpacing(8);
    buildPane(m_leftPane, m_leftLayout, m_leftDataset, m_leftType,
              m_leftChart, m_leftChartLay, true);

    // Divider
    QFrame* div = new QFrame(body);
    div->setObjectName("cvDivider");
    div->setFrameShape(QFrame::VLine);
    div->setFixedWidth(1);

    m_rightPane = new QFrame(body);
    m_rightPane->setObjectName("cvPane");
    m_rightLayout = new QVBoxLayout(m_rightPane);
    m_rightLayout->setContentsMargins(0, 0, 0, 0);
    m_rightLayout->setSpacing(8);
    buildPane(m_rightPane, m_rightLayout, m_rightDataset, m_rightType,
              m_rightChart, m_rightChartLay, false);

    bodyLay->addWidget(m_leftPane, 1);
    bodyLay->addWidget(div);
    bodyLay->addWidget(m_rightPane, 1);

    m_mainLayout->addWidget(body, 1);
}

void CompareView::buildPane(QFrame* /*pane*/, QVBoxLayout* layout,
                             QComboBox*& datasetCombo, QComboBox*& typeCombo,
                             QFrame*& chartFrame, QVBoxLayout*& chartLayout,
                             bool isLeft)
{
    // Toolbar row
    QFrame* toolbar = new QFrame();
    toolbar->setObjectName("cvPaneToolbar");
    toolbar->setFixedHeight(40);
    QHBoxLayout* tl = new QHBoxLayout(toolbar);
    tl->setContentsMargins(0, 0, 0, 0);
    tl->setSpacing(8);

    QLabel* label = new QLabel(isLeft ? "Dataset A:" : "Dataset B:");
    label->setObjectName("cvPaneLabel");
    QFont lf; lf.setPointSize(9); lf.setBold(true);
    label->setFont(lf);

    datasetCombo = new QComboBox();
    datasetCombo->setObjectName("cvDatasetCombo");
    datasetCombo->setMinimumHeight(30);
    datasetCombo->setMinimumWidth(180);
    datasetCombo->setCursor(Qt::PointingHandCursor);

    typeCombo = new QComboBox();
    typeCombo->setObjectName("cvTypeCombo");
    typeCombo->addItem("📈  Line", "line");
    typeCombo->addItem("🌊  Area", "area");
    typeCombo->addItem("📊  Bar",  "bar");
    typeCombo->setFixedHeight(30);
    typeCombo->setMinimumWidth(100);
    typeCombo->setCursor(Qt::PointingHandCursor);

    QPushButton* applyBtn = new QPushButton("Apply");
    applyBtn->setObjectName("cvApplyBtn");
    applyBtn->setFixedHeight(30);
    applyBtn->setMinimumWidth(60);
    applyBtn->setCursor(Qt::PointingHandCursor);

    // Capture copies for lambda
    QComboBox* dc = datasetCombo;
    QComboBox* tc = typeCombo;
    bool left = isLeft;

    connect(applyBtn, &QPushButton::clicked, [this, dc, tc, left]() {
        int idx = dc->currentIndex();
        if (idx < 0 || idx >= m_datasets.size()) return;
        QString dsId   = m_datasets[idx].id;
        QString ctype  = tc->currentData().toString();
        if (left)
            emit leftDatasetChangeRequested(dsId, ctype);
        else
            emit rightDatasetChangeRequested(dsId, ctype);
    });

    tl->addWidget(label);
    tl->addWidget(datasetCombo, 1);
    tl->addWidget(typeCombo);
    tl->addWidget(applyBtn);

    layout->addWidget(toolbar);

    // Chart frame
    chartFrame = new QFrame();
    chartFrame->setObjectName("cvChartFrame");
    chartLayout = new QVBoxLayout(chartFrame);
    chartLayout->setContentsMargins(0, 0, 0, 0);
    chartLayout->addStretch(1);

    layout->addWidget(chartFrame, 1);
}

void CompareView::setDatasets(const QList<Dataset>& datasets)
{
    m_datasets = datasets;
    for (QComboBox* cb : {m_leftDataset, m_rightDataset}) {
        cb->blockSignals(true);
        cb->clear();
        for (const Dataset& d : datasets)
            cb->addItem(d.name);
        cb->blockSignals(false);
    }
    // Default right to second dataset if available
    if (m_rightDataset && datasets.size() >= 2)
        m_rightDataset->setCurrentIndex(1);
}

static void swapChart(QVBoxLayout* layout, HoverChartView*& viewRef,
                      HoverChartView* newView, bool dark)
{
    while (layout->count() > 0) {
        QLayoutItem* item = layout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    viewRef = newView;
    if (newView) {
        newView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        newView->setMinimumHeight(400);
        newView->setDark(dark);
        layout->addWidget(newView, 1);
    } else {
        layout->addStretch(1);
    }
}

void CompareView::setLeftChart(HoverChartView* view)
{
    swapChart(m_leftChartLay, m_leftView, view, m_dark);
}

void CompareView::setRightChart(HoverChartView* view)
{
    swapChart(m_rightChartLay, m_rightView, view, m_dark);
}

void CompareView::applyTheme(bool dark)
{
    m_dark = dark;
    if (m_leftView)  m_leftView->setDark(dark);
    if (m_rightView) m_rightView->setDark(dark);
    setStyleSheet(buildStyleSheet(dark));
}

QString CompareView::buildStyleSheet(bool dark) const
{
    if (dark) {
        return R"(
            QWidget { background-color: #0f1117; color: #cdd4e0; }
            QFrame#cvTopBar  { background-color: #161b27; border-bottom: 1px solid #1e2535; }
            QFrame#cvSep, QFrame#cvDivider { background-color: #1e2535; }
            QFrame#cvBody    { background-color: #0f1117; }
            QFrame#cvPane    { background-color: #0f1117; }
            QFrame#cvPaneToolbar { background-color: transparent; }
            QFrame#cvChartFrame  { background-color: #161b27; border: 1px solid #1e2535; border-radius: 8px; }

            QLabel#cvTitle    { color: #e8eef8; }
            QLabel#cvSubtitle { color: #5c6880; }
            QLabel#cvPaneLabel { color: #94a3b8; }

            QPushButton#cvBackBtn {
                background-color: #1e2535; color: #94a3b8;
                border: 1px solid #2c3448; border-radius: 5px; padding: 0 14px;
            }
            QPushButton#cvBackBtn:hover { background-color: #252e44; }

            QComboBox#cvDatasetCombo, QComboBox#cvTypeCombo {
                background-color: #1e2535; color: #c8d0e0;
                border: 1px solid #2c3448; border-radius: 5px; padding: 0 8px;
            }
            QComboBox QAbstractItemView {
                background-color: #1e2535; color: #c8d0e0;
                selection-background-color: #2c3448;
            }

            QPushButton#cvApplyBtn {
                background-color: #2563eb; color: #ffffff;
                border: none; border-radius: 5px; font-weight: bold;
            }
            QPushButton#cvApplyBtn:hover { background-color: #1d4ed8; }
        )";
    } else {
        return R"(
            QWidget { background-color: #f4f6fb; color: #1e293b; }
            QFrame#cvTopBar  { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }
            QFrame#cvSep, QFrame#cvDivider { background-color: #e2e8f0; }
            QFrame#cvBody    { background-color: #f4f6fb; }
            QFrame#cvPane    { background-color: #f4f6fb; }
            QFrame#cvChartFrame  { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 8px; }

            QLabel#cvTitle    { color: #0f172a; }
            QLabel#cvSubtitle { color: #94a3b8; }
            QLabel#cvPaneLabel { color: #475569; }

            QPushButton#cvBackBtn {
                background-color: #f1f5f9; color: #475569;
                border: 1px solid #cbd5e1; border-radius: 5px; padding: 0 14px;
            }
            QPushButton#cvBackBtn:hover { background-color: #e2e8f0; }

            QComboBox#cvDatasetCombo, QComboBox#cvTypeCombo {
                background-color: #f8fafc; color: #1e293b;
                border: 1px solid #cbd5e1; border-radius: 5px; padding: 0 8px;
            }
            QComboBox QAbstractItemView {
                background-color: #ffffff; color: #1e293b;
                selection-background-color: #e2e8f0;
            }

            QPushButton#cvApplyBtn {
                background-color: #2563eb; color: #ffffff;
                border: none; border-radius: 5px; font-weight: bold;
            }
            QPushButton#cvApplyBtn:hover { background-color: #1d4ed8; }
        )";
    }
}
