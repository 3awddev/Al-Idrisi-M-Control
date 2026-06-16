#pragma once
#include <QWidget>
#include <QVector>
#include "core/TelemetryData.h"

class StripChartWidget;

class TelemetryPanel : public QWidget {
    Q_OBJECT
public:
    explicit TelemetryPanel(QWidget *parent = nullptr);
    void setHomePosition(double lat, double lon);

public slots:
    void onFrameUpdate(const TelemetryFrame &frame);
    void onStatsUpdate(const PacketStats &stats);

private:
    double m_homeLat = 31.6295;
    double m_homeLon = -7.9811;
    double m_lastDist = 0.0;
    QVector<StripChartWidget *> m_charts;
    StripChartWidget *m_gpsAltChart  = nullptr;
    StripChartWidget *m_baroAltChart = nullptr;
    StripChartWidget *m_speedChart   = nullptr;
    StripChartWidget *m_distanceChart= nullptr;
    StripChartWidget *m_rssiChart    = nullptr;
    StripChartWidget *m_snrChart     = nullptr;
    StripChartWidget *m_batteryChart = nullptr;

    struct {
        int total = 0;
        int dropped = 0;
    } m_stats;
};
