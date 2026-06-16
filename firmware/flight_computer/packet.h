#ifndef PACKET_H
#define PACKET_H

#include <Arduino.h>
#include <stdint.h>

#pragma pack(push, 1)
typedef struct {
    uint32_t  sequenceNum;
    uint32_t  timeS;
    float     latitude;
    float     longitude;
    float     gpsAltitude;
    float     gpsSpeed;
    uint8_t   satellites;
    float     baroAltitude;
    float     pressure;
    float     temperature;
    float     humidity;
    float     accelX;
    float     accelY;
    float     accelZ;
    float     gyroX;
    float     gyroY;
    float     gyroZ;
    float     snr;
    int16_t   rssi;
    uint16_t  batteryMV;
    uint8_t   valid;
    uint8_t   spare1;
    uint16_t  spare2;
} TelemetryFrame;
#pragma pack(pop)

uint8_t xorChecksum(const uint8_t *data, size_t len);
void buildPacket(TelemetryFrame &frame, uint8_t *buffer);

#endif
