#include "StripChartWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QPen>
#include <QFontMetrics>
#include <QLinearGradient>

StripChartWidget::StripChartWidget(const QString &title, const QString &unit,
                                   int maxSamples, QWidget *parent)
    : QWidget(parent), m_title(title), m_unit(unit), m_maxSamples(maxSamples)
{
    setMinimumSize(120, 80);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void StripChartWidget::addSample(double value)
{
    m_data.append(value);
    if (m_data.size() > m_maxSamples)
        m_data.removeFirst();
    if (!m_fixedRange)
        computeAutoRange();
    update();
}

void StripChartWidget::clear()
{
    m_data.clear();
    update();
}

void StripChartWidget::setYRange(double min, double max)
{
    m_rangeMin = min;
    m_rangeMax = max;
    m_fixedRange = true;
    update();
}

void StripChartWidget::autoRange()
{
    m_fixedRange = false;
    computeAutoRange();
    update();
}

void StripChartWidget::computeAutoRange()
{
    double minVal = 1e18, maxVal = -1e18;
    for (double v : m_data) {
        if (v < minVal) minVal = v;
        if (v > maxVal) maxVal = v;
    }
    int n = m_data.size();
    if (n < 2 || minVal == maxVal) {
        m_rangeMin = 0.0;
        m_rangeMax = 100.0;
        return;
    }
    double pad = (maxVal - minVal) * 0.15;
    if (pad < 1e-10) pad = fabs(maxVal) * 0.1 + 1.0;
    m_rangeMin = minVal - pad;
    m_rangeMax = maxVal + pad;
}

void StripChartWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    int w = width();
    int h = height();

    int leftM = 52, rightM = 10, topM = 28, bottomM = 22;
    int pw = w - leftM - rightM;
    int ph = h - topM - bottomM;
    if (pw < 10 || ph < 10) return;

    // card background
    p.setPen(QPen(QColor(210, 210, 210), 1));
    p.setBrush(Qt::white);
    p.drawRoundedRect(1, 1, w - 2, h - 2, 4, 4);

    // title
    QFont tf = font();
    tf.setPointSize(9);
    tf.setBold(true);
    p.setFont(tf);
    p.setPen(QColor(50, 50, 50));
    p.drawText(leftM, 2, pw, topM - 4, Qt::AlignLeft | Qt::AlignBottom, m_title);

    // unit label top right
    QFont uf = font();
    uf.setPointSize(8);
    p.setFont(uf);
    p.setPen(QColor(140, 140, 140));
    p.drawText(leftM, 2, pw, topM - 4, Qt::AlignRight | Qt::AlignBottom, m_unit);

    // plot area
    QRect plotRect(leftM, topM, pw, ph);
    p.setPen(QPen(QColor(200, 200, 200), 1));
    p.setBrush(QColor(248, 248, 248));
    p.drawRect(plotRect);

    // horizontal grid + labels
    QFont vf = font();
    vf.setPointSize(7);
    p.setFont(vf);
    for (int i = 0; i <= 4; ++i) {
        int yy = topM + ph * i / 4;
        if (i > 0 && i < 4) {
            p.setPen(QPen(QColor(230, 230, 230), 1, Qt::DashLine));
            p.drawLine(leftM + 1, yy, leftM + pw - 1, yy);
        }
        if (m_data.size() < 2) continue;
        double val = m_rangeMax - (m_rangeMax - m_rangeMin) * i / 4.0;
        QString lbl = (fabs(val) < 10) ? QString::number(val, 'f', 1)
                    : QString::number(val, 'f', 0);
        p.setPen(QColor(120, 120, 120));
        p.drawText(2, yy - 6, leftM - 6, 12, Qt::AlignRight | Qt::AlignVCenter, lbl);
    }

    // no data placeholder
    if (m_data.size() < 2) {
        p.setPen(QColor(180, 180, 180));
        QFont nf = font();
        nf.setPointSize(9);
        p.setFont(nf);
        p.drawText(plotRect, Qt::AlignCenter, "---");
        return;
    }

    double yRange = m_rangeMax - m_rangeMin;
    if (yRange < 1e-10) yRange = 1.0;

    // gradient fill under curve
    QLinearGradient grad(0, topM, 0, topM + ph);
    grad.setColorAt(0.0, QColor(230, 60, 90, 60));
    grad.setColorAt(1.0, QColor(230, 60, 90, 5));
    QPen fillPen(Qt::NoPen);
    p.setPen(fillPen);
    p.setBrush(grad);

    QPainterPath fillPath;
    int n = m_data.size();
    fillPath.moveTo(leftM, topM + ph);
    for (int i = 0; i < n; ++i) {
        double x = leftM + (double)i / (m_maxSamples - 1) * pw;
        double y = topM + ph * (1.0 - (m_data[i] - m_rangeMin) / yRange);
        if (i == 0) fillPath.lineTo(x, y);
        else        fillPath.lineTo(x, y);
    }
    fillPath.lineTo(leftM + (double)(n - 1) / (m_maxSamples - 1) * pw, topM + ph);
    fillPath.closeSubpath();
    p.drawPath(fillPath);

    // line
    QPainterPath linePath;
    for (int i = 0; i < n; ++i) {
        double x = leftM + (double)i / (m_maxSamples - 1) * pw;
        double y = topM + ph * (1.0 - (m_data[i] - m_rangeMin) / yRange);
        if (i == 0) linePath.moveTo(x, y);
        else        linePath.lineTo(x, y);
    }
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(230, 60, 90), 2));
    p.drawPath(linePath);

    // current value badge
    double lastVal = m_data.last();
    QString vs = (fabs(lastVal) < 10) ? QString::number(lastVal, 'f', 1)
               : QString::number(lastVal, 'f', 0);

    QFont bf = font();
    bf.setPointSize(11);
    bf.setBold(true);
    p.setFont(bf);
    QFontMetrics bfm(bf);
    int tw = bfm.horizontalAdvance(vs) + 10;
    int th = bfm.height() + 4;

    double lx = leftM + (double)(n - 1) / (m_maxSamples - 1) * pw;
    double ly = topM + ph * (1.0 - (lastVal - m_rangeMin) / yRange);
    int bx = qMin(static_cast<int>(lx + 4), leftM + pw - tw - 2);
    int by = qBound(topM + 2, static_cast<int>(ly) - th / 2, topM + ph - th - 2);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(230, 60, 90));
    p.drawRoundedRect(bx, by, tw, th, 3, 3);
    p.setPen(Qt::white);
    p.drawText(bx, by, tw, th, Qt::AlignCenter, vs);
}
