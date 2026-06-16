#pragma once
#include <QWidget>
#include "core/TelemetryData.h"

class StripChartWidget;

class EnvironmentPanel : public QWidget {
    Q_OBJECT
public:
    explicit EnvironmentPanel(QWidget *parent = nullptr);

public slots:
    void onFrameUpdate(const TelemetryFrame &frame);

private:
    StripChartWidget *m_pressureChart    = nullptr;
    StripChartWidget *m_temperatureChart = nullptr;
    StripChartWidget *m_humidityChart    = nullptr;
};
