#include "sensors.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BME280.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

static Adafruit_BME280 bme;
static bool bmeOK = false;

static Adafruit_MPU6050 mpu;
static bool mpuOK = false;

bool initBME280()
{
    bmeOK = bme.begin(0x76);
    if (!bmeOK) {
        bmeOK = bme.begin(0x77);
    }
    return bmeOK;
}

bool readBME280(float &pressure, float &temp, float &humidity)
{
    if (!bmeOK) {
        pressure = 0.0f;
        temp = 0.0f;
        humidity = 0.0f;
        return false;
    }
    pressure  = bme.readPressure();
    temp      = bme.readTemperature();
    humidity  = bme.readHumidity();
    return !isnan(pressure) && !isnan(temp) && !isnan(humidity);
}

bool initMPU6050()
{
    mpuOK = mpu.begin();
    if (mpuOK) {
        mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
        mpu.setGyroRange(MPU6050_RANGE_500_DEG);
        mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    }
    return mpuOK;
}

bool readMPU6050(float &ax, float &ay, float &az,
                 float &gx, float &gy, float &gz)
{
    if (!mpuOK) {
        ax = ay = az = 0.0f;
        gx = gy = gz = 0.0f;
        return false;
    }
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    ax = a.acceleration.x;
    ay = a.acceleration.y;
    az = a.acceleration.z;

    gx = g.gyro.x;
    gy = g.gyro.y;
    gz = g.gyro.z;

    return true;
}

void complementaryFilter(float ax, float ay, float az,
                         float gx, float gy, float gz,
                         float dt, float &roll, float &pitch)
{
    static float prevRoll = 0.0f, prevPitch = 0.0f;

    float accRoll  = atan2(ay, az) * 180.0f / PI;
    float accPitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0f / PI;

    float gyroRoll  = prevRoll  + gx * dt * 180.0f / PI;
    float gyroPitch = prevPitch + gy * dt * 180.0f / PI;

    const float alpha = 0.96f;
    roll  = alpha * gyroRoll  + (1.0f - alpha) * accRoll;
    pitch = alpha * gyroPitch + (1.0f - alpha) * accPitch;

    prevRoll  = roll;
    prevPitch = pitch;
}
