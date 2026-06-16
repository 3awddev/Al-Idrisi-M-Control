#include "TelemetryStore.h"
#include <QRandomGenerator>
#include <QDateTime>
#include <QtMath>

static constexpr double SEA_LEVEL_PRESSURE = 1013.25;
static constexpr double SCALE_HEIGHT = 8434.0;

static double standardPressure(double altitudeMeters)
{
    return SEA_LEVEL_PRESSURE * std::exp(-altitudeMeters / SCALE_HEIGHT);
}

TelemetryStore::TelemetryStore(QObject *parent)
    : QObject(parent)
    , m_simTimer(new QTimer(this))
{
    m_simTimer->setInterval(1000);
    connect(m_simTimer, &QTimer::timeout, this, [this]() {
        TelemetryFrame frame = generateSimulationFrame();
        onFrameReady(frame);
    });
}

void TelemetryStore::onFrameReady(const TelemetryFrame &frame)
{
    int seq = frame.sequenceNum;

    if (frame.valid && m_lastSeq >= 0) {
        if (seq == m_lastSeq) {
            ++m_stats.duplicateSeq;
            emit statsUpdated(m_stats);
            return;
        }
        if (seq > m_lastSeq + 1) {
            int gap = seq - m_lastSeq - 1;
            emit newEvent("WARNING",
                QString("%1 packet(s) lost (seq %2→%3)")
                    .arg(gap).arg(m_lastSeq).arg(seq));
        }
    }

    if (frame.valid) {
        m_lastSeq = seq;
        m_currentFrame = frame;
        double dt = (m_lastFrame.timestamp.isValid()
                     && frame.timestamp.isValid())
                    ? m_lastFrame.timestamp.msecsTo(frame.timestamp) / 1000.0
                    : 0.05;
        if (dt <= 0.0 || dt > 5.0)
            dt = 0.05;
        computeAttitude(frame, dt);
        m_currentFrame.roll = qRadiansToDegrees(m_rollFilter);
        m_currentFrame.pitch = qRadiansToDegrees(m_pitchFilter);
        m_currentFrame.yaw = qRadiansToDegrees(m_yawFilter);

        m_history.append(m_currentFrame);
        if (m_history.size() > MAX_HISTORY)
            m_history.removeFirst();

        m_lastFrame = m_currentFrame;

        ++m_stats.totalPackets;
        emit statsUpdated(m_stats);
        emit currentFrameChanged(m_currentFrame);
        emit historyUpdated(m_currentFrame);
    }
}

void TelemetryStore::computeAttitude(const TelemetryFrame &frame, double dt)
{
    double ax = frame.accelX;
    double ay = frame.accelY;
    double az = frame.accelZ;
    double gx = qDegreesToRadians(frame.gyroX);
    double gy = qDegreesToRadians(frame.gyroY);
    double gz = qDegreesToRadians(frame.gyroZ);

    double accelRoll = std::atan2(ay, std::sqrt(ax * ax + az * az));
    double accelPitch = std::atan2(-ax, std::sqrt(ay * ay + az * az));

    m_rollFilter = ALPHA * (m_rollFilter + gx * dt) + (1.0 - ALPHA) * accelRoll;
    m_pitchFilter = ALPHA * (m_pitchFilter + gy * dt) + (1.0 - ALPHA) * accelPitch;
    m_yawFilter += gz * dt;

    if (m_yawFilter < 0.0) m_yawFilter += 2.0 * M_PI;
    if (m_yawFilter >= 2.0 * M_PI) m_yawFilter -= 2.0 * M_PI;
}

void TelemetryStore::startSimulation()
{
    if (m_simRunning)
        return;

    m_simRunning = true;
    m_simAltitude = 460.0;
    m_simTime = 0.0;
    m_simSeq = 0;
    m_rollFilter = 0.0;
    m_pitchFilter = 0.0;
    m_yawFilter = 0.0;
    m_stats = PacketStats{};
    m_history.clear();

    emit newEvent("INFO", "Simulation started — ascending from Marrakesh");
    m_simTimer->start();
}

void TelemetryStore::stopSimulation()
{
    if (!m_simRunning)
        return;

    m_simRunning = false;
    m_simTimer->stop();
    emit newEvent("INFO", "Simulation stopped");
}

void TelemetryStore::logBadChecksum()
{
    ++m_stats.badChecksum;
    emit statsUpdated(m_stats);
}

void TelemetryStore::logParseError()
{
    ++m_stats.parseErrors;
    emit statsUpdated(m_stats);
}

TelemetryFrame TelemetryStore::generateSimulationFrame()
{
    TelemetryFrame frame;

    auto *rng = QRandomGenerator::global();

    auto randDouble = [rng](double min, double max) -> double {
        return min + (max - min) * rng->generateDouble();
    };

    m_simAltitude += 5.0;
    if (m_simAltitude > 30000.0)
        m_simAltitude = 460.0;

    m_simTime += 1.0;
    ++m_simSeq;

    frame.sequenceNum = m_simSeq;
    frame.timeS = m_simTime;
    frame.latitude = 31.6295 + randDouble(-0.002, 0.002);
    frame.longitude = -7.9811 + randDouble(-0.002, 0.002);
    frame.gpsAltitude = m_simAltitude;
    frame.gpsSpeed = randDouble(0.0, 3.0);
    frame.satellites = (m_simAltitude < 18000)
                       ? static_cast<uint8_t>(rng->bounded(8u, 13u))
                       : static_cast<uint8_t>(rng->bounded(3u, 7u));
    frame.baroAltitude = m_simAltitude;
    frame.pressure = standardPressure(m_simAltitude);
    frame.temperature = 25.0 - (m_simAltitude * 0.0065);
    if (frame.temperature < -60.0)
        frame.temperature = -60.0 + randDouble(-2.0, 2.0);
    frame.humidity = std::max(5.0, 50.0 - (m_simAltitude / 600.0));
    frame.accelX = randDouble(-0.2, 0.2);
    frame.accelY = randDouble(-0.2, 0.2);
    frame.accelZ = 9.8 + randDouble(-0.1, 0.1);
    frame.gyroX = randDouble(-1.0, 1.0);
    frame.gyroY = randDouble(-1.0, 1.0);
    frame.gyroZ = randDouble(-1.0, 1.0);
    frame.batteryMV = static_cast<int>(
        4100.0 - (m_simAltitude / 30000.0) * 1100.0 + rng->bounded(-20, 20));
    frame.rssi = static_cast<int>(
        -50.0 - (m_simAltitude / 30000.0) * 40.0 + rng->bounded(-5, 5));
    frame.snr = static_cast<float>(
        12.0 - (m_simAltitude / 30000.0) * 6.0 + randDouble(-0.5, 0.5));
    frame.timestamp = QDateTime::currentDateTime();
    frame.valid = true;

    return frame;
}
