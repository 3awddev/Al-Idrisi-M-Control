#include "MissionLogger.h"
#include <QDir>

static const char *CSV_HEADER =
    "SEQ,TIME_S,LAT,LON,GPS_ALT_M,GPS_SPD_KMH,SATS,"
    "BARO_ALT_M,PRESS_HPA,TEMP_C,HUM_PCT,"
    "AX_MPS2,AY_MPS2,AZ_MPS2,GX_DPS,GY_DPS,GZ_DPS,"
    "BAT_MV,RSSI_DBM,SNR_DB,"
    "ROLL_DEG,PITCH_DEG,YAW_DEG,"
    "RECEIVE_TIME\n";

MissionLogger::MissionLogger(QObject *parent)
    : QObject(parent)
{
}

MissionLogger::~MissionLogger()
{
    stopAutoLog();
}

void MissionLogger::startAutoLog()
{
    if (m_autoLogging)
        return;

    QDir().mkpath("logs");
    QString fileName = QString("logs/alid_mission_%1.csv")
                           .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss"));

    m_autoFile.setFileName(fileName);
    if (!m_autoFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit newEvent("ERROR", "Failed to open auto-log: " + m_autoFile.errorString());
        return;
    }

    m_autoStream.setDevice(&m_autoFile);
    writeHeader(m_autoStream);
    m_autoLogging = true;
    emit newEvent("INFO", "Auto-log started: " + fileName);
}

void MissionLogger::stopAutoLog()
{
    if (!m_autoLogging)
        return;

    m_autoLogging = false;
    m_autoFile.close();
    emit newEvent("INFO", "Auto-log stopped");
}

bool MissionLogger::exportCSV(const QString &filePath,
                               const QVector<TelemetryFrame> &history)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit newEvent("ERROR", "Export failed: " + file.errorString());
        return false;
    }

    QTextStream stream(&file);
    writeHeader(stream);
    for (const auto &frame : history)
        writeFrame(stream, frame);
    file.close();

    emit newEvent("INFO", "Exported " + QString::number(history.size())
                          + " frames to " + filePath);
    return true;
}

void MissionLogger::onFrameReady(const TelemetryFrame &frame)
{
    if (!m_autoLogging)
        return;
    writeFrame(m_autoStream, frame);
    m_autoStream.flush();
}

void MissionLogger::writeHeader(QTextStream &stream)
{
    stream << CSV_HEADER;
}

void MissionLogger::writeFrame(QTextStream &stream, const TelemetryFrame &f)
{
    stream << f.sequenceNum << ','
           << f.timeS << ','
           << f.latitude << ','
           << f.longitude << ','
           << f.gpsAltitude << ','
           << f.gpsSpeed << ','
           << static_cast<int>(f.satellites) << ','
           << f.baroAltitude << ','
           << f.pressure << ','
           << f.temperature << ','
           << f.humidity << ','
           << f.accelX << ','
           << f.accelY << ','
           << f.accelZ << ','
           << f.gyroX << ','
           << f.gyroY << ','
           << f.gyroZ << ','
           << f.batteryMV << ','
           << f.rssi << ','
           << f.snr << ','
           << f.roll << ','
           << f.pitch << ','
           << f.yaw << ','
           << f.timestamp.toString(Qt::ISODate) << '\n';
}
