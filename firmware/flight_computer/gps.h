#ifndef GPS_H
#define GPS_H

#include <Arduino.h>

bool initGPS();
bool readGPS(float &lat, float &lon, float &alt,
             float &speed, uint8_t &sats);

#endif
