#include "lora.h"
#include "config.h"
#include <SPI.h>
#include <LoRa.h>

bool initLoRa()
{
    LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

    if (!LoRa.begin(LORA_FREQ)) {
        return false;
    }

    LoRa.setSpreadingFactor(LORA_SF);
    LoRa.setSignalBandwidth(LORA_BW);
    LoRa.setCodingRate4(LORA_CR);
    LoRa.setSyncWord(LORA_SYNC_WORD);
    LoRa.setTxPower(17, PA_OUTPUT_PA_BOOST_PIN);

    return true;
}

bool sendPacket(const uint8_t *data, size_t len)
{
    LoRa.beginPacket();
    LoRa.write(data, len);
    LoRa.endPacket();
    return true;
}
