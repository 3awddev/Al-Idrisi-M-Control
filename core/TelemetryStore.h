#pragma once
#include <QObject>
#include <QVector>
#include <QTimer>
#include <cmath>
#include "TelemetryData.h"
#include "GeoCalculator.h"

class TelemetryStore : public QObject {
    Q_OBJECT
public:
    explicit TelemetryStore(QObject *parent = nullptr);

    [[nodiscard]] const TelemetryFrame &currentFrame() const { return m_currentFrame; }
    [[nodiscard]] const QVector<TelemetryFrame> &history() const { return m_history; }
    [[nodiscard]] const PacketStats &stats() const { return m_stats; }
    [[nodiscard]] bool isSimulationRunning() const { return m_simRunning; }

public slots:
    void onFrameReady(const TelemetryFrame &frame);
    void startSimulation();
    void stopSimulation();
    void logBadChecksum();
    void logParseError();

signals:
    void currentFrameChanged(const TelemetryFrame &frame);
    void historyUpdated(const TelemetryFrame &newFrame);
    void statsUpdated(const PacketStats &stats);
    void newEvent(const QString &level, const QString &message);

private:
    void computeAttitude(const TelemetryFrame &frame, double dt);
    [[nodiscard]] TelemetryFrame generateSimulationFrame();

    TelemetryFrame m_currentFrame;
    TelemetryFrame m_lastFrame;
    QVector<TelemetryFrame> m_history;
    PacketStats m_stats;
    QTimer *m_simTimer = nullptr;
    bool m_simRunning = false;

    static constexpr int MAX_HISTORY = 10000;
    static constexpr double ALPHA = 0.98;

    double m_rollFilter = 0.0;
    double m_pitchFilter = 0.0;
    double m_yawFilter = 0.0;
    int m_lastSeq = -1;

    double m_simAltitude = 460.0;
    double m_simTime = 0.0;
    int m_simSeq = 0;
};
