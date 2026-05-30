#include "ui/ChartCard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QSizePolicy>

ChartCard::ChartCard(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("chartCard");
    buildUI();
    applyTheme(true);
}

void ChartCard::buildUI()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    // ── Toolbar ──────────────────────────────────────────────────────────────
    QFrame* toolbar = new QFrame(this);
    toolbar->setObjectName("cardToolbar");
    toolbar->setFixedHeight(32);

    m_toolbar = new QHBoxLayout(toolbar);
    m_toolbar->setContentsMargins(8, 0, 8, 0);
    m_toolbar->setSpacing(6);

    m_typeCombo = new QComboBox(toolbar);
    m_typeCombo->setObjectName("chartTypeCombo");
    m_typeCombo->addItem("📈  Line",  "line");
    m_typeCombo->addItem("🌊  Area",  "area");
    m_typeCombo->addItem("📊  Bar",   "bar");
    m_typeCombo->setFixedHeight(24);
    m_typeCombo->setMinimumWidth(100);
    m_typeCombo->setCursor(Qt::PointingHandCursor);

    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            [this](int idx) {
                emit typeChanged(m_typeCombo->itemData(idx).toString());
            });

    m_expandBtn = new QPushButton("⛶", toolbar);
    m_expandBtn->setObjectName("expandBtn");
    m_expandBtn->setFixedSize(24, 24);
    m_expandBtn->setCursor(Qt::PointingHandCursor);
    m_expandBtn->setToolTip("Open full-screen view");
    connect(m_expandBtn, &QPushButton::clicked,
            this, &ChartCard::expandRequested);

    m_toolbar->addWidget(m_typeCombo);
    m_toolbar->addStretch();
    m_toolbar->addWidget(m_expandBtn);

    m_layout->addWidget(toolbar);

    // Chart placeholder — replaced by setChartView()
    m_layout->addStretch(1);
}

void ChartCard::setChartView(HoverChartView* view)
{
    // Remove old chart / stretch
    while (m_layout->count() > 1) {
        QLayoutItem* item = m_layout->takeAt(1);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    m_chartView = view;
    if (view) {
        view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        view->setMinimumHeight(220);
        m_layout->addWidget(view, 1);
        view->setDark(m_dark);
    } else {
        m_layout->addStretch(1);
    }
}

QString ChartCard::selectedType() const
{
    return m_typeCombo->currentData().toString();
}

void ChartCard::setTypeSwitcherEnabled(bool on)
{
    m_typeCombo->setVisible(on);
}

void ChartCard::applyTheme(bool dark)
{
    m_dark = dark;
    if (m_chartView) m_chartView->setDark(dark);

    if (dark) {
        setStyleSheet(
            "QFrame#chartCard {"
            "  background-color: #161b27;"
            "  border: 1px solid #1e2535;"
            "  border-radius: 8px;"
            "}"
            "QFrame#cardToolbar {"
            "  background-color: #131720;"
            "  border-bottom: 1px solid #1e2535;"
            "  border-radius: 0;"
            "}"
            "QComboBox#chartTypeCombo {"
            "  background-color: #1e2535; color: #94a3b8;"
            "  border: 1px solid #2c3448; border-radius: 4px;"
            "  padding: 0 6px; font-size: 8pt;"
            "}"
            "QComboBox#chartTypeCombo QAbstractItemView {"
            "  background-color: #1e2535; color: #94a3b8;"
            "  selection-background-color: #2c3448;"
            "}"
            "QPushButton#expandBtn {"
            "  background-color: #1e2535; color: #94a3b8;"
            "  border: 1px solid #2c3448; border-radius: 4px; font-size: 11pt;"
            "}"
            "QPushButton#expandBtn:hover { background-color: #252e44; color: #c8d0e0; }"
        );
    } else {
        setStyleSheet(
            "QFrame#chartCard {"
            "  background-color: #ffffff;"
            "  border: 1px solid #e2e8f0;"
            "  border-radius: 8px;"
            "}"
            "QFrame#cardToolbar {"
            "  background-color: #f8fafc;"
            "  border-bottom: 1px solid #e2e8f0;"
            "  border-radius: 0;"
            "}"
            "QComboBox#chartTypeCombo {"
            "  background-color: #f1f5f9; color: #475569;"
            "  border: 1px solid #cbd5e1; border-radius: 4px;"
            "  padding: 0 6px; font-size: 8pt;"
            "}"
            "QComboBox#chartTypeCombo QAbstractItemView {"
            "  background-color: #ffffff; color: #1e293b;"
            "  selection-background-color: #e2e8f0;"
            "}"
            "QPushButton#expandBtn {"
            "  background-color: #f1f5f9; color: #475569;"
            "  border: 1px solid #cbd5e1; border-radius: 4px; font-size: 11pt;"
            "}"
            "QPushButton#expandBtn:hover { background-color: #e2e8f0; }"
        );
    }
}
