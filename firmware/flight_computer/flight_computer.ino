#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>

#include "config.h"
#include "packet.h"
#include "sensors.h"
#include "gps.h"
#include "lora.h"

static TelemetryFrame frame;
static uint8_t txBuffer[PACKET_SIZE];
static uint32_t sequenceNum = 0;

static bool sdOK = false;
static bool loraOK = false;
static bool bmeOK = false;
static bool mpuOK = false;
static bool gpsOK = false;

static File logFile;

float readBatteryMV()
{
    int raw = analogRead(BAT_PIN);
    float voltage = raw * (3.3f / 4095.0f) * BAT_DIVIDER_RATIO;
    return voltage * 1000.0f;
}

void logToSD(const uint8_t *packet, size_t len)
{
    if (!sdOK) return;
    logFile.write(packet, len);
    logFile.flush();
}

void setup()
{
    Serial.begin(SERIAL_BAUD);

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    pinMode(CAM_TRIGGER, OUTPUT);
    digitalWrite(CAM_TRIGGER, LOW);

    Wire.begin(I2C_SDA, I2C_SCL);

    bmeOK = initBME280();
    mpuOK = initMPU6050();
    gpsOK = initGPS();
    loraOK = initLoRa();

    if (!loraOK) {
        Serial.println("FATAL: LoRa init failed");
        while (1) {
            digitalWrite(LED_PIN, !digitalRead(LED_PIN));
            delay(200);
        }
    }

    pinMode(BAT_PIN, INPUT);

    if (SD.begin(SD_CS)) {
        sdOK = true;
        char filename[32];
        sprintf(filename, "/flight_%lu.csv", millis());
        logFile = SD.open(filename, FILE_WRITE);
    }

    memset(&frame, 0, sizeof(frame));
    frame.valid = 0x01;

    digitalWrite(LED_PIN, HIGH);
    Serial.println("Al-Idrisi M-1 Flight Computer ready");
}

void loop()
{
    static unsigned long lastTick = 0;
    unsigned long now = millis();

    if (now - lastTick < LOOP_DELAY_MS) {
        return;
    }
    lastTick = now;

    frame.sequenceNum = sequenceNum++;
    frame.timeS = now / 1000;

    float pressure = 0, temp = 0, humidity = 0;
    bmeOK = readBME280(pressure, temp, humidity);
    frame.pressure     = pressure;
    frame.temperature  = temp;
    frame.humidity     = humidity;

    float baroAlt = 44330.0f * (1.0f - pow(pressure / 101325.0f, 1.0f / 5.255f));
    frame.baroAltitude = baroAlt;

    float ax, ay, az, gx, gy, gz;
    mpuOK = readMPU6050(ax, ay, az, gx, gy, gz);
    frame.accelX = ax;
    frame.accelY = ay;
    frame.accelZ = az;
    frame.gyroX  = gx;
    frame.gyroY  = gy;
    frame.gyroZ  = gz;

    float lat, lon, alt, speed;
    uint8_t sats;
    gpsOK = readGPS(lat, lon, alt, speed, sats);
    frame.latitude    = lat;
    frame.longitude   = lon;
    frame.gpsAltitude = alt;
    frame.gpsSpeed    = speed;
    frame.satellites  = sats;

    frame.batteryMV = (uint16_t)readBatteryMV();

    frame.snr  = 0.0f;
    frame.rssi = 0;

    buildPacket(frame, txBuffer);

    if (loraOK) {
        sendPacket(txBuffer, PACKET_SIZE);
    }

    logToSD(txBuffer, PACKET_SIZE);

    digitalWrite(LED_PIN, !digitalRead(LED_PIN));

    Serial.print("TX #");
    Serial.print(frame.sequenceNum);
    Serial.print(" GPS:");
    Serial.print(lat, 4);
    Serial.print(",");
    Serial.print(lon, 4);
    Serial.print(" ALT:");
    Serial.print(baroAlt, 1);
    Serial.print("m BAT:");
    Serial.print(frame.batteryMV);
    Serial.println("mV");

    // Listen for command packets from ground in the RX window
    if (loraOK) {
        int cmdSize = LoRa.parsePacket();
        if (cmdSize == 5) {
            uint8_t cmd[5];
            int i = 0;
            while (LoRa.available() && i < 5)
                cmd[i++] = (uint8_t)LoRa.read();

            // Validate command sync
            if (cmd[0] == CMD_SYNC_0 && cmd[1] == CMD_SYNC_1 && cmd[2] == CMD_SYNC_2) {
                uint8_t cksum = 0;
                for (int j = 0; j < 4; j++) cksum ^= cmd[j];
                if (cksum == cmd[4]) {
                    if (cmd[3] == CMD_START_CAMERA) {
                        digitalWrite(CAM_TRIGGER, HIGH);
                        Serial.println("CMD: START CAMERA");
                    } else if (cmd[3] == CMD_STOP_CAMERA) {
                        digitalWrite(CAM_TRIGGER, LOW);
                        Serial.println("CMD: STOP CAMERA");
                    }
                }
            }
        }
    }
}
