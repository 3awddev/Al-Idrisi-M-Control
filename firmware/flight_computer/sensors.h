#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>

bool initBME280();
bool readBME280(float &pressure, float &temp, float &humidity);

bool initMPU6050();
bool readMPU6050(float &ax, float &ay, float &az,
                 float &gx, float &gy, float &gz);

void complementaryFilter(float ax, float ay, float az,
                         float gx, float gy, float gz,
                         float dt, float &roll, float &pitch);

#endif
