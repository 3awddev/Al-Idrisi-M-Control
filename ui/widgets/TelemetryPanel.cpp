#include "TelemetryPanel.h"
#include "StripChartWidget.h"
#include "core/GeoCalculator.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFrame>
#include <QScrollArea>

TelemetryPanel::TelemetryPanel(QWidget *parent)
    : QWidget(parent)
{
    auto createChart = [&](const QString &title, const QString &unit) {
        auto *c = new StripChartWidget(title, unit, 120);
        c->setMinimumHeight(120);
        m_charts.append(c);
        return c;
    };

    m_gpsAltChart   = createChart("GPS Altitude", "m");
    m_baroAltChart  = createChart("Baro Altitude", "m");
    m_speedChart    = createChart("Speed", "km/h");
    m_distanceChart = createChart("Distance from Home", "km");
    m_rssiChart     = createChart("RSSI", "dBm");
    m_snrChart      = createChart("SNR", "dB");
    m_batteryChart  = createChart("Battery", "V");

    auto *grid = new QGridLayout();
    grid->setSpacing(6);
    grid->addWidget(m_gpsAltChart,   0, 0); grid->addWidget(m_baroAltChart,  0, 1);
    grid->addWidget(m_speedChart,    1, 0); grid->addWidget(m_distanceChart, 1, 1);
    grid->addWidget(m_rssiChart,     2, 0); grid->addWidget(m_snrChart,      2, 1);
    grid->addWidget(m_batteryChart,  3, 0, 1, 2);

    auto *info = new QLabel(" Packets: 0     Dropped: 0     Droprate: 0%");
    info->setObjectName("telemetryStats");
    info->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    info->setStyleSheet(
        "QLabel { background: #f0f0f0; border: 1px solid #ddd; border-radius: 4px;"
        " padding: 4px 8px; font-size: 11px; }");

    auto *content = new QWidget(this);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(8, 8, 8, 8);
    contentLayout->setSpacing(6);
    contentLayout->addLayout(grid);
    contentLayout->addWidget(info);

    auto *scroll = new QScrollArea(this);
    scroll->setWidget(content);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(scroll);
}

void TelemetryPanel::setHomePosition(double lat, double lon)
{
    m_homeLat = lat;
    m_homeLon = lon;
}

void TelemetryPanel::onFrameUpdate(const TelemetryFrame &frame)
{
    m_gpsAltChart->addSample(frame.gpsAltitude);
    m_baroAltChart->addSample(frame.baroAltitude);
    m_speedChart->addSample(frame.gpsSpeed);

    double distKm = 0.0;
    if (frame.valid && frame.latitude != 0.0 && frame.longitude != 0.0) {
        distKm = GeoCalculator::haversine(
            m_homeLat, m_homeLon, frame.latitude, frame.longitude) / 1000.0;
        m_lastDist = distKm;
    }
    m_distanceChart->addSample(m_lastDist);
    m_rssiChart->addSample(static_cast<double>(frame.rssi));
    m_snrChart->addSample(static_cast<double>(frame.snr));
    m_batteryChart->addSample(frame.batteryMV / 1000.0);
}

void TelemetryPanel::onStatsUpdate(const PacketStats &stats)
{
    m_stats.total = stats.totalPackets;
    m_stats.dropped = stats.badChecksum + stats.parseErrors + stats.duplicateSeq;

    auto *info = findChild<QLabel *>("telemetryStats");
    if (!info) return;
    double rate = m_stats.total > 0
        ? 100.0 * m_stats.dropped / m_stats.total : 0.0;
    info->setText(QString(" Packets: %1     Dropped: %2     Droprate: %3%")
                  .arg(m_stats.total).arg(m_stats.dropped)
                  .arg(rate, 0, 'f', 1));
}
