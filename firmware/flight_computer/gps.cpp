#include "gps.h"
#include <Arduino.h>
#include <TinyGPS++.h>

static TinyGPSPlus gps;

bool initGPS()
{
    Serial2.begin(9600, SERIAL_8N1, 16, 17);
    return true;
}

bool readGPS(float &lat, float &lon, float &alt,
             float &speed, uint8_t &sats)
{
    while (Serial2.available() > 0) {
        gps.encode(Serial2.read());
    }

    lat   = gps.location.isValid()  ? gps.location.lat()  : 0.0f;
    lon   = gps.location.isValid()  ? gps.location.lng()  : 0.0f;
    alt   = gps.altitude.isValid()  ? gps.altitude.meters() : 0.0f;
    speed = gps.speed.isValid()     ? gps.speed.mps()     : 0.0f;
    sats  = gps.satellites.isValid()? gps.satellites.value() : 0;

    return gps.location.isValid();
}
