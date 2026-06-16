#pragma once
#include <QObject>
#include <QByteArray>
#include <QString>
#include "TelemetryData.h"

class PacketParser : public QObject {
    Q_OBJECT
public:
    explicit PacketParser(QObject *parent = nullptr);

    [[nodiscard]] static bool validateChecksum(const QByteArray &line);
    [[nodiscard]] TelemetryFrame parse(const QByteArray &line);

signals:
    void frameReady(const TelemetryFrame &frame);
    void parseError(const QString &reason, const QByteArray &raw);

public slots:
    void onRawPacket(const QByteArray &line);
};
