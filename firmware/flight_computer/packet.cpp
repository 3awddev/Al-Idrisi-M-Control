#include "packet.h"
#include "config.h"

static const uint8_t SYNC_BYTES[] = {0xAA, 0x55, 0x4D};

uint8_t xorChecksum(const uint8_t *data, size_t len)
{
    uint8_t cksum = 0;
    for (size_t i = 0; i < len; i++) {
        cksum ^= data[i];
    }
    return cksum;
}

void buildPacket(TelemetryFrame &frame, uint8_t *buffer)
{
    size_t offset = 0;

    memcpy(&buffer[offset], SYNC_BYTES, sizeof(SYNC_BYTES));
    offset += sizeof(SYNC_BYTES);

    buffer[offset++] = PAYLOAD_LENGTH;

    memcpy(&buffer[offset], &frame, sizeof(TelemetryFrame));
    offset += sizeof(TelemetryFrame);

    buffer[offset] = xorChecksum(&buffer[4], PAYLOAD_LENGTH);
}
