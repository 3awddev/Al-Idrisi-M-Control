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

// Serial
#define SERIAL_BAUD  115200

// Status LEDs
#define LED_BLUE     25
#define LED_GREEN    26
#define LED_RED      27

// Watchdog timeout in seconds
#define WDT_TIMEOUT  10

// Ring buffer size for received packets
#define RX_BUF_SIZE  256

#endif
