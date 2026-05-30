#pragma once

#include "data/DataModels.h"
#include "ui/HoverChartView.h"

#include <QFrame>
#include <QList>

class QComboBox;
class QPushButton;
class QVBoxLayout;
class QHBoxLayout;
class QLabel;

// ─────────────────────────────────────────────────────────────────────────────
// ChartCard
//
// Wraps a HoverChartView in a card with:
//   • Type-switcher dropdown (Line / Area / Bar)
//   • Expand button that emits expandRequested()
// Used for all mini charts in the dashboard grid (not the master chart).
// ─────────────────────────────────────────────────────────────────────────────
class ChartCard : public QFrame
{
    Q_OBJECT

public:
    explicit ChartCard(QWidget* parent = nullptr);

    // Supply a new chart view (replaces any previous one).
    void setChartView(HoverChartView* view);

    // The currently selected chart type ("line" | "area" | "bar")
    QString selectedType() const;

    // Update card styling
    void applyTheme(bool dark);

    // Disable type switcher (used for master / overview card)
    void setTypeSwitcherEnabled(bool on);

signals:
    void typeChanged(QString newType);   // emitted when dropdown changes
    void expandRequested();              // emitted when expand button clicked

private:
    void buildUI();

    QVBoxLayout*    m_layout      = nullptr;
    QHBoxLayout*    m_toolbar     = nullptr;
    QComboBox*      m_typeCombo   = nullptr;
    QPushButton*    m_expandBtn   = nullptr;
    HoverChartView* m_chartView   = nullptr;   // owned
    bool            m_dark        = true;
};
