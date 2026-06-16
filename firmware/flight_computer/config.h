#ifndef CONFIG_H
#define CONFIG_H

// LoRa module pin mapping (ESP32 to SX1278)
#define LORA_CS      5
#define LORA_RST     14
#define LORA_DIO0    2

// LoRa parameters
#define LORA_FREQ    433.0f
#define LORA_SF      12
#define LORA_BW      125.0f
#define LORA_CR      5
#define LORA_SYNC_WORD 0x12

// I2C
#define I2C_SDA      21
#define I2C_SCL      22

// GPS on Serial2
#define GPS_BAUD     9600
#define GPS_RX_PIN   16
#define GPS_TX_PIN   17

// SD card SPI
#define SD_CS        4

// Battery ADC
#define BAT_PIN      34
#define BAT_DIVIDER_RATIO 2.0f

// Status LED
#define LED_PIN      2

// Camera trigger output (connects to ESP32-CAM GPIO12)
#define CAM_TRIGGER  13

// Serial
#define SERIAL_BAUD  115200

// Loop delay (ms) — 1 Hz telemetry
#define LOOP_DELAY_MS 1000

// Packet size: sync(3) + length(1) + TelemetryFrame(77) + checksum(1) = 82
#define PAYLOAD_LENGTH 77
#define PACKET_SIZE 82

// Command sync bytes (for 5-byte commands from ground)
#define CMD_SYNC_0   0xBB
#define CMD_SYNC_1   0x66
#define CMD_SYNC_2   0x4D

#define CMD_START_CAMERA 0x01
#define CMD_STOP_CAMERA  0x02

#endif
