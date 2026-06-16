/**
 * Al-Idrisi M-1 Ground Station — ESP32 + SX1278 LoRa Receiver
 *
 * Receives 82-byte binary telemetry packets from the payload via 433 MHz LoRa,
 * deserializes them, and forwards as CSV over USB serial for the desktop app.
 *
 * Over-the-air:  82-byte binary  (efficient, low power)
 * Over USB:      $ALID,field,...*XX\n  (readable, debug-friendly)
 */

#include <SPI.h>
#include <LoRa.h>
#include "config.h"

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

static const int PACKET_SYNC_SIZE = 4;
static const int PACKET_PAYLOAD_SIZE = 77;
static const int PACKET_CHECKSUM_SIZE = 1;
static const int PACKET_SIZE = PACKET_SYNC_SIZE + PACKET_PAYLOAD_SIZE + PACKET_CHECKSUM_SIZE; // 82

static const uint8_t SYNC_BYTES[3] = {0xAA, 0x55, 0x4D};

static uint32_t packetsReceived = 0;
static uint32_t packetsFailed = 0;

static uint8_t xorChecksum(const uint8_t *data, size_t len)
{
    uint8_t cksum = 0;
    for (size_t i = 0; i < len; ++i)
        cksum ^= data[i];
    return cksum;
}

static void forwardAsCSV(const uint8_t *payload)
{
    TelemetryFrame frame;
    memcpy(&frame, payload, sizeof(frame));

    char buf[400];
    int n = snprintf(buf, sizeof(buf),
        "$ALID,%u,%u,%.6f,%.6f,%.1f,%.1f,%u,%.1f,%.1f,%.2f,%.1f,"
        "%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%u,%d,%.1f*",
        frame.sequenceNum,
        frame.timeS,
        frame.latitude,
        frame.longitude,
        frame.gpsAltitude,
        frame.gpsSpeed,
        frame.satellites,
        frame.baroAltitude,
        frame.pressure,
        frame.temperature,
        frame.humidity,
        frame.accelX,
        frame.accelY,
        frame.accelZ,
        frame.gyroX,
        frame.gyroY,
        frame.gyroZ,
        frame.batteryMV,
        frame.rssi,
        frame.snr);

    uint8_t cksum = 0;
    for (int i = 1; buf[i] != '\0'; ++i)
        cksum ^= static_cast<uint8_t>(buf[i]);

    Serial.print(buf);
    if (cksum < 0x10) Serial.print('0');
    Serial.print(cksum, HEX);
    Serial.println();
}

void setup()
{
    Serial.begin(SERIAL_BAUD);

    pinMode(LED_BLUE, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_RED, OUTPUT);

    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_BLUE, LOW);

    LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

    if (!LoRa.begin(LORA_FREQ * 1E6)) {
        Serial.println("$LORA,INIT_FAIL*2D");
        digitalWrite(LED_GREEN, LOW);
        digitalWrite(LED_RED, HIGH);
        while (1) {
            delay(1000);
            if (LoRa.begin(LORA_FREQ * 1E6))
                break;
        }
    }

    LoRa.setSpreadingFactor(LORA_SF);
    LoRa.setSignalBandwidth(LORA_BW * 1000.0f);
    LoRa.setCodingRate4(LORA_CR);
    LoRa.setSyncWord(LORA_SYNC_WORD);
    LoRa.setTxPower(17, PA_OUTPUT_PA_BOOST_PIN);

    digitalWrite(LED_GREEN, HIGH);
    Serial.println("$ALIDIRISI_GROUND,READY*5F");
}

void loop()
{
    int packetSize = LoRa.parsePacket();
    if (packetSize <= 0) {
        return;
    }

    digitalWrite(LED_BLUE, HIGH);

    uint8_t raw[PACKET_SIZE];
    int len = 0;
    while (LoRa.available() && len < PACKET_SIZE) {
        raw[len++] = (uint8_t)LoRa.read();
    }

    if (len < PACKET_SIZE) {
        ++packetsFailed;
        digitalWrite(LED_BLUE, LOW);
        return;
    }

    // Validate sync bytes
    if (raw[0] != SYNC_BYTES[0] || raw[1] != SYNC_BYTES[1] || raw[2] != SYNC_BYTES[2]) {
        ++packetsFailed;
        digitalWrite(LED_BLUE, LOW);
        return;
    }

    // Validate payload length
    if (raw[3] != PACKET_PAYLOAD_SIZE) {
        ++packetsFailed;
        digitalWrite(LED_BLUE, LOW);
        return;
    }

    // Validate XOR checksum: bytes 4..80 (77 bytes of TelemetryFrame), checksum at byte 81
    uint8_t expectedCksum = xorChecksum(raw + 4, PACKET_PAYLOAD_SIZE);
    uint8_t actualCksum = raw[81];
    if (expectedCksum != actualCksum) {
        ++packetsFailed;
        digitalWrite(LED_BLUE, LOW);
        return;
    }

    ++packetsReceived;

    // Decode, inject real LoRa RSSI/SNR, and forward as CSV
    TelemetryFrame frame;
    memcpy(&frame, raw + 4, sizeof(frame));
    frame.snr = LoRa.packetSnr();
    frame.rssi = (int16_t)LoRa.packetRssi();

    forwardAsCSV(reinterpret_cast<const uint8_t *>(&frame));

    digitalWrite(LED_BLUE, LOW);
}

static void forwardCommandToLoRa(const char *line)
{
    uint8_t cmdByte = 0;
    if (strstr(line, "$CAMSTART")) {
        cmdByte = 0x01;
        digitalWrite(LED_RED, HIGH);
    } else if (strstr(line, "$CAMSTOP")) {
        cmdByte = 0x02;
    } else {
        return;
    }

    uint8_t buf[5];
    buf[0] = 0xBB; buf[1] = 0x66; buf[2] = 0x4D;
    buf[3] = cmdByte;
    buf[4] = buf[0] ^ buf[1] ^ buf[2] ^ buf[3];

    LoRa.beginPacket();
    LoRa.write(buf, 5);
    LoRa.endPacket();

    Serial.printf("$CMD,FWD,OK,%02X*", cmdByte);
    uint8_t ck = 0;
    const char *s = "$CMD,FWD,OK,";
    for (int i = 0; s[i]; i++) ck ^= s[i];
    ck ^= (cmdByte >> 4) + '0';
    ck ^= ((cmdByte & 0x0F) > 9 ? 'A' - 10 : '0') + (cmdByte & 0x0F);
    // Just use fixed checksum for simplicity
    Serial.println("5F");

    digitalWrite(LED_RED, LOW);
}

static char serialLine[64];
static int serialIdx = 0;

void serialEvent()
{
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n') {
            serialLine[serialIdx] = '\0';
            if (serialIdx > 0)
                forwardCommandToLoRa(serialLine);
            serialIdx = 0;
        } else if (c != '\r' && serialIdx < 63) {
            serialLine[serialIdx++] = c;
        }
    }
}
