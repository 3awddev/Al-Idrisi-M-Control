#include "PacketParser.h"
#include <QByteArrayView>

static const char PREFIX[] = "$ALID";

PacketParser::PacketParser(QObject *parent)
    : QObject(parent)
{
}

bool PacketParser::validateChecksum(const QByteArray &line)
{
    int starIdx = line.lastIndexOf('*');
    if (starIdx < 1)
        return false;
    if (starIdx + 3 > line.size())
        return false;
    QByteArrayView hexPart(line.constData() + starIdx + 1, 2);
    bool ok = false;
    int expected = hexPart.toInt(&ok, 16);
    if (!ok)
        return false;
    char calculated = 0;
    for (int i = 1; i < starIdx; ++i)
        calculated ^= line[i];
    return static_cast<int>(static_cast<unsigned char>(calculated)) == expected;
}

TelemetryFrame PacketParser::parse(const QByteArray &line)
{
    TelemetryFrame frame;
    frame.timestamp = QDateTime::currentDateTime();

    int starIdx = line.indexOf('*');
    QByteArray data = (starIdx >= 0) ? line.left(starIdx) : line;
    QList<QByteArray> fields = data.split(',');

    if (fields.size() < 21) {
        frame.valid = false;
        return frame;
    }

    auto toDouble = [](const QByteArray &s) -> double {
        bool ok = false;
        double v = s.toDouble(&ok);
        return ok ? v : 0.0;
    };
    auto toInt = [](const QByteArray &s) -> int {
        bool ok = false;
        int v = s.toInt(&ok);
        return ok ? v : 0;
    };

    frame.sequenceNum = toInt(fields[1]);
    frame.timeS       = toDouble(fields[2]);
    frame.latitude    = toDouble(fields[3]);
    frame.longitude   = toDouble(fields[4]);
    frame.gpsAltitude = toDouble(fields[5]);
    frame.gpsSpeed    = toDouble(fields[6]);
    frame.satellites  = static_cast<uint8_t>(toInt(fields[7]));
    frame.baroAltitude= toDouble(fields[8]);
    frame.pressure    = toDouble(fields[9]);
    frame.temperature = toDouble(fields[10]);
    frame.humidity    = toDouble(fields[11]);
    frame.accelX      = toDouble(fields[12]);
    frame.accelY      = toDouble(fields[13]);
    frame.accelZ      = toDouble(fields[14]);
    frame.gyroX       = toDouble(fields[15]);
    frame.gyroY       = toDouble(fields[16]);
    frame.gyroZ       = toDouble(fields[17]);
    frame.batteryMV   = toInt(fields[18]);
    frame.rssi        = toInt(fields[19]);
    {
        bool ok = false;
        float v = fields[20].toFloat(&ok);
        frame.snr = ok ? v : 0.0f;
    }

    frame.valid = true;
    return frame;
}

void PacketParser::onRawPacket(const QByteArray &line)
{
    if (!line.startsWith(PREFIX)) {
        emit parseError("Invalid preamble: " + QString::fromLatin1(line.left(10)), line);
        return;
    }
    if (!validateChecksum(line)) {
        emit parseError("Checksum mismatch", line);
        return;
    }
    TelemetryFrame frame = parse(line);
    if (!frame.valid) {
        emit parseError("Field count mismatch", line);
        return;
    }
    emit frameReady(frame);
}
