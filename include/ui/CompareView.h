#pragma once

#include "data/DataModels.h"
#include "ui/HoverChartView.h"
#include <QWidget>

class QLabel;
class QPushButton;
class QComboBox;
class QHBoxLayout;
class QVBoxLayout;
class QFrame;

// ─────────────────────────────────────────────────────────────────────────────
// CompareView
//
// Side-by-side comparison of two datasets.
// Each pane has its own dataset selector + chart type selector.
// ─────────────────────────────────────────────────────────────────────────────
class CompareView : public QWidget
{
    Q_OBJECT

public:
    explicit CompareView(QWidget* parent = nullptr);

    void setDatasets(const QList<Dataset>& datasets);
    void setLeftChart(HoverChartView* view);
    void setRightChart(HoverChartView* view);
    void applyTheme(bool dark);

signals:
    void backPressed();
    void leftDatasetChangeRequested(QString datasetId, QString chartType);
    void rightDatasetChangeRequested(QString datasetId, QString chartType);

private:
    void buildUI();
    void buildPane(QFrame* pane, QVBoxLayout* layout,
                   QComboBox*& datasetCombo, QComboBox*& typeCombo,
                   QFrame*& chartFrame, QVBoxLayout*& chartLayout,
                   bool isLeft);
    QString buildStyleSheet(bool dark) const;

    QVBoxLayout*  m_mainLayout     = nullptr;
    QFrame*       m_topBar         = nullptr;
    QPushButton*  m_backBtn        = nullptr;

    QFrame*       m_leftPane       = nullptr;
    QVBoxLayout*  m_leftLayout     = nullptr;
    QComboBox*    m_leftDataset    = nullptr;
    QComboBox*    m_leftType       = nullptr;
    QFrame*       m_leftChart      = nullptr;
    QVBoxLayout*  m_leftChartLay   = nullptr;
    HoverChartView* m_leftView     = nullptr;

    QFrame*       m_rightPane      = nullptr;
    QVBoxLayout*  m_rightLayout    = nullptr;
    QComboBox*    m_rightDataset   = nullptr;
    QComboBox*    m_rightType      = nullptr;
    QFrame*       m_rightChart     = nullptr;
    QVBoxLayout*  m_rightChartLay  = nullptr;
    HoverChartView* m_rightView    = nullptr;

    QList<Dataset> m_datasets;
    bool           m_dark = true;
};
