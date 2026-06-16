#include "EnvironmentPanel.h"
#include "StripChartWidget.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include <QScrollArea>

EnvironmentPanel::EnvironmentPanel(QWidget *parent)
    : QWidget(parent)
{
    m_pressureChart    = new StripChartWidget("Pressure", "hPa", 120);
    m_pressureChart->setMinimumHeight(120);
    m_temperatureChart = new StripChartWidget("Temperature", "°C", 120);
    m_temperatureChart->setMinimumHeight(120);
    m_humidityChart    = new StripChartWidget("Humidity", "%RH", 120);
    m_humidityChart->setMinimumHeight(120);

    auto *grid = new QGridLayout();
    grid->setSpacing(6);
    grid->addWidget(m_temperatureChart, 0, 0);
    grid->addWidget(m_humidityChart,    0, 1);
    grid->addWidget(m_pressureChart,    1, 0, 1, 2);

    auto *content = new QWidget(this);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(8, 8, 8, 8);
    contentLayout->setSpacing(6);
    contentLayout->addLayout(grid);

    auto *scroll = new QScrollArea(this);
    scroll->setWidget(content);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(scroll);
}

void EnvironmentPanel::onFrameUpdate(const TelemetryFrame &frame)
{
    m_pressureChart->addSample(frame.pressure);
    m_temperatureChart->addSample(frame.temperature);
    m_humidityChart->addSample(frame.humidity);
}
