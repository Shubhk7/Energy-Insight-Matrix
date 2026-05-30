#include "ui/HoverChartView.h"

#include <QPainter>
#include <QPen>
#include <QFont>
#include <QFontMetrics>
#include <QtCharts/QLineSeries>
#include <QtCharts/QAbstractAxis>
#include <QDebug>
#include <cmath>
#include <limits>

HoverChartView::HoverChartView(QChart* chart, QWidget* parent)
    : QChartView(chart, parent)
    , m_dark(true)
{
    setMouseTracking(true);
    setRenderHint(QPainter::Antialiasing);

    m_tooltip = new QLabel(this);
    m_tooltip->setObjectName("hoverTooltip");
    m_tooltip->setWordWrap(false);
    m_tooltip->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_tooltip->hide();
    m_tooltip->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_tooltip->setContentsMargins(8, 6, 8, 6);

    setDark(m_dark);
}

void HoverChartView::setDark(bool dark)
{
    m_dark = dark;
    if (dark) {
        m_tooltip->setStyleSheet(
            "QLabel#hoverTooltip {"
            "  background-color: #0f1117;"
            "  color: #e2e8f0;"
            "  border: 1px solid #2563eb;"
            "  border-radius: 6px;"
            "  font-size: 9pt;"
            "  padding: 6px 10px;"
            "}"
        );
    } else {
        m_tooltip->setStyleSheet(
            "QLabel#hoverTooltip {"
            "  background-color: #ffffff;"
            "  color: #1e293b;"
            "  border: 1px solid #2563eb;"
            "  border-radius: 6px;"
            "  font-size: 9pt;"
            "  padding: 6px 10px;"
            "}"
        );
    }
}

void HoverChartView::rebuildPointCache()
{
    m_points.clear();
    if (!chart()) return;

    for (QAbstractSeries* s : chart()->series()) {
        auto* ls = qobject_cast<QLineSeries*>(s);
        if (!ls) continue;
        const QString name = ls->name();
        for (const QPointF& p : ls->points()) {
            m_points.append({name, p.x(), p.y()});
        }
    }
}

void HoverChartView::mouseMoveEvent(QMouseEvent* event)
{
    QChartView::mouseMoveEvent(event);
    updateCrosshair(event->pos());
}

void HoverChartView::leaveEvent(QEvent* event)
{
    QChartView::leaveEvent(event);
    hideCrosshair();
}

void HoverChartView::updateCrosshair(const QPoint& pos)
{
    if (!chart() || m_points.isEmpty()) return;

    // Map widget pixel → chart value
    QPointF chartPos = chart()->mapToValue(QPointF(pos));
    qreal hoverX = chartPos.x();

    // Find the closest X value across all points
    qreal bestDist = std::numeric_limits<qreal>::max();
    qreal bestX    = hoverX;
    for (const SeriesPoint& sp : m_points) {
        qreal d = std::abs(sp.x - hoverX);
        if (d < bestDist) { bestDist = d; bestX = sp.x; }
    }

    // Collect all series Y values at bestX
    QMap<QString, qreal> vals;
    for (const SeriesPoint& sp : m_points) {
        if (std::abs(sp.x - bestX) < 0.001)
            vals[sp.seriesName] = sp.y;
    }

    if (vals.isEmpty()) { hideCrosshair(); return; }

    // Map bestX back to widget X coordinate for crosshair line
    QPointF crossPt = chart()->mapToPosition(QPointF(bestX, 0));
    m_crosshairPos  = QPointF(crossPt.x(), pos.y());
    m_crosshairVisible = true;

    // Build tooltip text
    QString year = QString::number((int)bestX);
    QString html = "<b>Year: " + year + "</b>";
    for (auto it = vals.begin(); it != vals.end(); ++it) {
        QString valStr = QString::number(it.value(), 'f', 2);
        html += "<br>" + it.key() + ": <b>" + valStr + "</b>";
    }
    m_tooltip->setText(html);
    m_tooltip->setTextFormat(Qt::RichText);
    m_tooltip->adjustSize();

    // Position tooltip — prefer right of crosshair, flip left near edge
    int tx = pos.x() + 14;
    int ty = pos.y() - m_tooltip->height() / 2;
    if (tx + m_tooltip->width() + 8 > width())
        tx = pos.x() - m_tooltip->width() - 14;
    if (ty < 4) ty = 4;
    if (ty + m_tooltip->height() > height() - 4)
        ty = height() - m_tooltip->height() - 4;

    m_tooltip->move(tx, ty);
    m_tooltip->show();
    m_tooltip->raise();

    update(); // trigger repaint for crosshair
}

void HoverChartView::hideCrosshair()
{
    m_crosshairVisible = false;
    m_tooltip->hide();
    update();
}

void HoverChartView::paintEvent(QPaintEvent* event)
{
    QChartView::paintEvent(event);

    if (!m_crosshairVisible || !chart()) return;

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, false);

    QColor lineColor = m_dark ? QColor(100, 130, 200, 120) : QColor(37, 99, 235, 100);
    QPen pen(lineColor, 1, Qt::DashLine);
    pen.setDashPattern({4, 3});
    painter.setPen(pen);

    // Vertical line at bestX
    int x = (int)m_crosshairPos.x();
    QRect plotArea = chart()->plotArea().toRect();
    painter.drawLine(x, plotArea.top(), x, plotArea.bottom());

    // Small circle at the crosshair X
    QColor dotColor = m_dark ? QColor(147, 197, 253) : QColor(37, 99, 235);
    painter.setPen(QPen(dotColor, 2));
    painter.setBrush(dotColor);
    painter.drawEllipse(QPoint(x, (int)m_crosshairPos.y()), 4, 4);
}
