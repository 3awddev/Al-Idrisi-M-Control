#pragma once
#include <QString>
#include <QDateTime>
#include <cstdint>

struct TelemetryFrame {
    int      sequenceNum = 0;
    double   timeS       = 0.0;
    double   latitude    = 0.0;
    double   longitude   = 0.0;
    double   gpsAltitude = 0.0;
    double   gpsSpeed    = 0.0;
    uint8_t  satellites  = 0;
    double   baroAltitude= 0.0;
    double   pressure    = 0.0;
    double   temperature = 0.0;
    double   humidity    = 0.0;
    double   accelX      = 0.0;
    double   accelY      = 0.0;
    double   accelZ      = 0.0;
    double   gyroX       = 0.0;
    double   gyroY       = 0.0;
    double   gyroZ       = 0.0;
    int      batteryMV   = 0;
    int      rssi        = 0;
    float    snr         = 0.0f;
    QDateTime timestamp;
    bool     valid       = false;

    double   roll        = 0.0;
    double   pitch       = 0.0;
    double   yaw         = 0.0;
};

struct PacketStats {
    int totalPackets  = 0;
    int badChecksum   = 0;
    int parseErrors   = 0;
    int duplicateSeq  = 0;
};
