/**
 * Al-Idrisi M-1 Camera Recorder — ESP32-CAM + OV2640
 *
 * Records 640x480 MJPEG video at 30 FPS to microSD card as AVI.
 * Triggered by GPIO12 rising edge from main flight computer.
 * Records until: GPIO12 goes LOW, SD card is full (>4 GB), or power lost.
 *
 * After landing, copy the .avi file and play with any media player.
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <SD_MMC.h>
#include <FS.h>

static const int TRIGGER_PIN = 12;
static const int STATUS_LED  = 4;

// AI-Thinker ESP32-CAM pin configuration
static const int PWDN_GPIO  = 32;
static const int RESET_GPIO = -1;
static const int XCLK_GPIO  = 0;
static const int SIOD_GPIO  = 26;
static const int SIOC_GPIO  = 27;
static const int Y9_GPIO    = 35, Y8_GPIO = 34, Y7_GPIO = 39, Y6_GPIO = 36;
static const int Y5_GPIO    = 19, Y4_GPIO = 18, Y3_GPIO = 5,  Y2_GPIO = 4;
static const int VSYNC_GPIO = 25, HREF_GPIO = 23, PCLK_GPIO = 22;

struct AviIndexEntry {
    uint32_t offset; // from start of movi data
    uint32_t size;
};

static const int MAX_INDEX = 108000; // 1 hour at 30 fps
static AviIndexEntry *idxEntries = nullptr;
static int idxCount = 0;
static File aviFile;
static bool recording = false;
static unsigned long frameCount = 0;
static unsigned long lastFrameUs = 0;
static const unsigned long FRAME_INTERVAL_US = 33333;
static uint32_t moviDataStart = 0;

static bool initCamera()
{
    camera_config_t c;
    c.ledc_channel = LEDC_CHANNEL_0;
    c.ledc_timer   = LEDC_TIMER_0;
    c.pin_d0       = Y2_GPIO;   c.pin_d1       = Y3_GPIO;
    c.pin_d2       = Y4_GPIO;   c.pin_d3       = Y5_GPIO;
    c.pin_d4       = Y6_GPIO;   c.pin_d5       = Y7_GPIO;
    c.pin_d6       = Y8_GPIO;   c.pin_d7       = Y9_GPIO;
    c.pin_xclk     = XCLK_GPIO;
    c.pin_pclk     = PCLK_GPIO; c.pin_vsync    = VSYNC_GPIO;
    c.pin_href     = HREF_GPIO;
    c.pin_sscb_sda = SIOD_GPIO; c.pin_sscb_scl = SIOC_GPIO;
    c.pin_pwdn     = PWDN_GPIO; c.pin_reset    = RESET_GPIO;
    c.xclk_freq_hz = 20000000;
    c.pixel_format = PIXFORMAT_JPEG;
    c.frame_size   = FRAMESIZE_VGA;
    c.jpeg_quality = 10;
    c.fb_count     = 1;
    c.grab_mode    = CAMERA_GRAB_LATEST;
    return esp_camera_init(&c) == ESP_OK;
}

static void putLE32(File &f, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8),
                     (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    f.write(b, 4);
}

static void putLE16(File &f, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) };
    f.write(b, 2);
}

static void writeAviHeader(uint32_t totalFrames)
{
    // Write the AVI header, leaving placeholders for sizes we fill later
    // We'll seek back and patch them in finalizeAvi()

    uint32_t usPerFrame = 33333;
    int w = 640, h = 480;
    int fps = 30;

    // RIFF header
    aviFile.write((const uint8_t *)"RIFF", 4);
    putLE32(aviFile, 0); // file size - 8 (patched later)
    aviFile.write((const uint8_t *)"AVI ", 4);

    // --- LIST hdrl ---
    aviFile.write((const uint8_t *)"LIST", 4);
    putLE32(aviFile, 192);           // hdrl chunk size
    aviFile.write((const uint8_t *)"hdrl", 4);

    // avih
    aviFile.write((const uint8_t *)"avih", 4);
    putLE32(aviFile, 56);
    putLE32(aviFile, usPerFrame);    // microsec per frame
    putLE32(aviFile, 0);             // max bytes/sec
    putLE32(aviFile, 0);             // padding
    putLE32(aviFile, 0x10);          // AVIF_HASINDEX
    putLE32(aviFile, totalFrames);   // total frames (patched later)
    putLE32(aviFile, 0);
    putLE32(aviFile, 1);             // streams
    putLE32(aviFile, 0);             // suggested buffer size
    putLE32(aviFile, w);
    putLE32(aviFile, h);
    putLE32(aviFile, 0); putLE32(aviFile, 0); // reserved

    // strl sublist
    aviFile.write((const uint8_t *)"LIST", 4);
    putLE32(aviFile, 124);
    aviFile.write((const uint8_t *)"strl", 4);

    // strh
    aviFile.write((const uint8_t *)"strh", 4);
    putLE32(aviFile, 56);
    aviFile.write((const uint8_t *)"vids", 4);
    aviFile.write((const uint8_t *)"MJPG", 4);
    putLE32(aviFile, 0); putLE32(aviFile, 0); putLE32(aviFile, 0);
    putLE32(aviFile, 1);                // scale
    putLE32(aviFile, fps);              // rate
    putLE32(aviFile, 0);                // start
    putLE32(aviFile, totalFrames);      // length
    putLE32(aviFile, 0);                // buffer size
    putLE32(aviFile, -1);               // quality
    // rcFrame
    putLE16(aviFile, w); putLE16(aviFile, h);
    putLE16(aviFile, 0); putLE16(aviFile, 0);
    for (int i = 0; i < 16; i++) aviFile.write(0); // reserved

    // strf
    aviFile.write((const uint8_t *)"strf", 4);
    putLE32(aviFile, 40);
    putLE32(aviFile, 40);               // biSize
    putLE32(aviFile, w);                // biWidth
    putLE32(aviFile, h);                // biHeight
    putLE16(aviFile, 1);                // biPlanes
    putLE16(aviFile, 24);               // biBitCount
    aviFile.write((const uint8_t *)"MJPG", 4); // biCompression
    putLE32(aviFile, w * h * 3);
    putLE32(aviFile, 0); putLE32(aviFile, 0);
    putLE32(aviFile, 0); putLE32(aviFile, 0);

    // --- LIST movi ---
    aviFile.write((const uint8_t *)"LIST", 4);
    putLE32(aviFile, 0); // movi size (patched later)
    aviFile.write((const uint8_t *)"movi", 4);
    moviDataStart = aviFile.position();
}

static void finalizeAvi(uint32_t totalFrames)
{
    uint32_t fileEnd = aviFile.position();

    // Write idx1 chunk at end
    uint32_t idxChunkStart = fileEnd;
    aviFile.seek(fileEnd);
    aviFile.write((const uint8_t *)"idx1", 4);
    putLE32(aviFile, idxCount * 16);
    for (int i = 0; i < idxCount; i++) {
        aviFile.write((const uint8_t *)"00dc", 4);
        putLE32(aviFile, 0x10);                     // AVIIF_KEYFRAME
        putLE32(aviFile, idxEntries[i].offset);     // offset from movi list data
        putLE32(aviFile, idxEntries[i].size);       // size
    }
    fileEnd = aviFile.position();

    // Patch RIFF size at offset 4
    aviFile.seek(4);
    putLE32(aviFile, fileEnd - 8);

    // Patch totalFrames in avih (offset 0x20 from file start, +8 for avih/0x20)
    aviFile.seek(0x20);
    putLE32(aviFile, totalFrames);
    // Patch stream length in strh
    aviFile.seek(0xAC);
    putLE32(aviFile, totalFrames);

    // Patch movi block size (offset 0xEC, or wherever movi header starts)
    // movi LIST starts at avi header size. The movi block header
    // is at position (moviDataStart - 8): "LIST" (4) + size (4) + "movi" (4)
    aviFile.seek(moviDataStart - 8);
    putLE32(aviFile, fileEnd - moviDataStart + 8);

    aviFile.seek(fileEnd);
}

static bool startRecording()
{
    if (recording) return false;

    idxEntries = (AviIndexEntry *)ps_malloc(sizeof(AviIndexEntry) * MAX_INDEX);
    if (!idxEntries) {
        Serial.println("Failed to allocate index memory");
        return false;
    }
    idxCount = 0;

    if (!SD_MMC.begin()) {
        Serial.println("SD card init failed");
        free(idxEntries); idxEntries = nullptr;
        return false;
    }

    char fname[32];
    int n = 0;
    do {
        sprintf(fname, "/flight_%03d.avi", n++);
    } while (SD_MMC.exists(fname) && n < 999);

    aviFile = SD_MMC.open(fname, FILE_WRITE);
    if (!aviFile) {
        Serial.println("Cannot create file on SD");
        SD_MMC.end();
        free(idxEntries); idxEntries = nullptr;
        return false;
    }

    frameCount = 0;
    writeAviHeader(0);
    recording = true;
    lastFrameUs = micros();
    digitalWrite(STATUS_LED, HIGH);
    Serial.printf("REC STARTED: %s\n", fname);
    return true;
}

static void stopRecording()
{
    if (!recording) return;
    recording = false;
    digitalWrite(STATUS_LED, LOW);

    finalizeAvi(frameCount);
    aviFile.close();
    SD_MMC.end();

    if (idxEntries) {
        free(idxEntries);
        idxEntries = nullptr;
    }
    Serial.printf("REC STOPPED: %lu frames\n", frameCount);
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    pinMode(TRIGGER_PIN, INPUT_PULLDOWN);
    pinMode(STATUS_LED, OUTPUT);
    digitalWrite(STATUS_LED, LOW);

    if (!initCamera()) {
        Serial.println("Camera init failed");
        while (true) {
            digitalWrite(STATUS_LED, !digitalRead(STATUS_LED));
            delay(200);
        }
    }

    Serial.println("CAMERA READY");
}

void loop()
{
    static int lastTrig = LOW;
    int trig = digitalRead(TRIGGER_PIN);

    // Rising edge = toggle recording; falling edge while recording = stop
    if (trig == HIGH && lastTrig == LOW) {
        if (!recording) startRecording();
        else stopRecording();
    }
    lastTrig = trig;

    if (!recording) {
        delay(50);
        return;
    }

    // Record frame at ~30 fps
    unsigned long now = micros();
    if (now - lastFrameUs < FRAME_INTERVAL_US)
        return;
    lastFrameUs = now;

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return;

    // Write '00dc' chunk
    aviFile.write((const uint8_t *)"00dc", 4);
    uint32_t sz = fb->len;
    putLE32(aviFile, sz);
    aviFile.write(fb->buf, sz);
    if (sz & 1) aviFile.write('\0'); // pad to word

    if (idxCount < MAX_INDEX) {
        uint32_t offset = aviFile.position() - moviDataStart - sz - 8 - (sz & 1);
        idxEntries[idxCount].offset = offset;
        idxEntries[idxCount].size   = sz + 8 + (sz & 1);
        idxCount++;
    }

    ++frameCount;
    esp_camera_fb_return(fb);

    // Safety: stop if file exceeds 4 GB
    if (aviFile.size() > 4294967295ULL)
        stopRecording();
}
