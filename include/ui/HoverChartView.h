#pragma once

#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QLabel>
#include <QMouseEvent>
#include <QPointF>

// ─────────────────────────────────────────────────────────────────────────────
// HoverChartView
//
// A QChartView subclass that draws a stock-style crosshair and shows a
// floating tooltip with the nearest data point values whenever the mouse
// moves over the chart area.
// ─────────────────────────────────────────────────────────────────────────────
class HoverChartView : public QChartView
{
    Q_OBJECT

public:
    explicit HoverChartView(QChart* chart, QWidget* parent = nullptr);

    // Call once after all series are attached so we can collect point data.
    void rebuildPointCache();

    void setDark(bool dark);

signals:
    void pointHovered(qreal x, QMap<QString, qreal> yValues);

protected:
    void mouseMoveEvent(QMouseEvent* event)  override;
    void leaveEvent(QEvent* event)           override;
    void paintEvent(QPaintEvent* event)      override;

private:
    void updateCrosshair(const QPoint& pos);
    void hideCrosshair();

    struct SeriesPoint {
        QString seriesName;
        qreal   x;
        qreal   y;
    };

    QList<SeriesPoint>  m_points;     // flat sorted list of all series points
    QLabel*             m_tooltip;    // floating tooltip widget
    bool                m_dark        = true;
    bool                m_crosshairVisible = false;
    QPointF             m_crosshairPos;   // in widget coordinates
    QString             m_tooltipText;
};
