# Al-Idrisi M-1 Control

Mission monitoring ground station for the Al-Idrisi M-1 high-altitude balloon payload. Built with **Qt6/C++17** on the desktop side and **Arduino/ESP32** on the embedded side.

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        AL-IDRISI M-1 SYSTEM                             │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                          │
│  ┌─────────────────────┐    433 MHz LoRa      ┌──────────────────────┐  │
│  │  FLIGHT COMPUTER    │ ◄──────────────────►  │  GROUND STATION      │  │
│  │  ESP32 + SX1278     │   82-byte binary      │  ESP32 + SX1278      │  │
│  │                     │   packets @ 1 Hz      │                      │  │
│  │  ┌─ BME280 (P/T/H)  │                       │  USB Serial (CSV)    │  │
│  │  ├─ MPU6050 (6-DOF) │                       │       │              │  │
│  │  ├─ ATGM336H (GPS)  │                       │       ▼              │  │
│  │  ├─ SD card (log)   │                       │  DESKTOP APP         │  │
│  │  └─ Battery ADC     │                       │  Qt6/C++17           │  │
│  └─────────┬───────────┘                       └──────────────────────┘  │
│            │                                                             │
│            │ GPIO12 rising edge                                          │
│            ▼                                                             │
│  ┌─────────────────────┐                                                 │
│  │  CAMERA RECORDER    │                                                 │
│  │  ESP32-CAM + OV2640 │                                                 │
│  │  640x480 MJPEG AVI  │                                                 │
│  │  to microSD @ 30fps │                                                 │
│  └─────────────────────┘                                                 │
│                                                                          │
│  ┌─────────────────────┐                                                 │
│  │  TELEMETRY PACKET   │  82 bytes over the air                          │
│  │  Format:            │                                                 │
│  │  [AA 55 4D] [4D]    │  Sync (3) + Length (1) + Frame (77) + XOR (1) │
│  │  [77-byte frame]    │                                                 │
│  │  [XOR checksum]     │                                                 │
│  └─────────────────────┘                                                 │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## Table of Contents

- [Hardware Stack](#hardware-stack)
- [Repository Layout](#repository-layout)
- [Desktop: Data Pipeline](#desktop-data-pipeline)
- [Desktop: Command Pipeline](#desktop-command-pipeline)
- [Binary Protocol Reference](#binary-protocol-reference)
- [Desktop UI Walkthrough](#desktop-ui-walkthrough)
- [Firmware: Flight Computer](#firmware-flight-computer)
- [Firmware: Ground Station](#firmware-ground-station)
- [Firmware: Camera Recorder](#firmware-camera-recorder)
- [Build & Deploy](#build--deploy)
- [Simulation Mode](#simulation-mode)
- [Configuration Reference](#configuration-reference)

---

## Hardware Stack

| Component | Qty | Role | Interface |
|-----------|-----|------|-----------|
| ESP32-WROOM-32 | 2 | Flight computer, Ground station | SPI, I2C, UART |
| ESP32-CAM (OV2640) | 1 | Camera recorder | GPIO trigger, SD card |
| SX1278 (433 MHz) | 2 | LoRa radio | SPI |
| BME280 | 1 | Pressure / Temp / Humidity | I2C (0x76/0x77) |
| MPU6050 | 1 | 6-DOF IMU | I2C (0x68) |
| ATGM336H | 1 | GPS receiver | Serial2 (9600 baud) |
| SD card module | 1 | Onboard data logging | SPI (CS=4) |
| 18650 + TP4056 | 1 | Power supply | ADC (pin 34, 2:1 divider) |

---

## Repository Layout

```
AlIdrisiMControl/
├── CMakeLists.txt                 # Qt6 build definition (CMake + AUTOMOC + AUTORCC)
├── main.cpp                       # Entry point: Fusion style, light palette, MainWindow
│
├── core/                          # ── Business Logic Layer ──
│   ├── TelemetryData.h            # TelemetryFrame (25 fields) + PacketStats
│   ├── TelemetryStore.h/cpp       # Central store: ingestion, attitude filter, simulation
│   ├── PacketParser.h/cpp         # $ALID CSV parser with XOR checksum validation
│   ├── MissionLogger.h/cpp        # Auto-log to logs/alid_mission_*.csv, manual export
│   └── GeoCalculator.h            # Haversine distance, bearing (header-only)
│
├── comms/                         # ── Communications Layer ──
│   └── SerialLink.h/cpp           # Serial port: connect, line splitting, sendCommand, watchdog
│
├── ui/                            # ── User Interface Layer ─-
│   ├── MainWindow.h/cpp           # QMainWindow: menus, toolbar, docks, signal wiring
│   ├── dialogs/
│   │   └── ConnectionDialog.h/cpp # Serial port + baud rate selection
│   └── widgets/
│       ├── TelemetryPanel.h/cpp   # 7 strip charts (alt, speed, distance, RSSI, SNR, batt)
│       ├── EnvironmentPanel.h/cpp # 3 strip charts (temp, humidity, pressure)
│       ├── StripChartWidget.h/cpp # QPainter-based real-time sparkline (120 samples)
│       ├── MapWidget.h/cpp        # QWebEngineView + Leaflet (OSM tiles + QWebChannel)
│       ├── AttitudeWidget.h/cpp   # Qt3D: satellite model with roll/pitch/yaw rotation
│       └── MissionLog.h/cpp       # Color-coded event log
│
├── firmware/                      # ── Embedded Firmware ──
│   ├── flight_computer/
│   │   ├── flight_computer.ino    # Main: 1Hz loop, sensor read, LoRa TX, cmd RX
│   │   ├── config.h               # Pin definitions + protocol constants
│   │   ├── sensors.h/cpp          # BME280 + MPU6050 wrappers (Adafruit)
│   │   ├── packet.h/cpp           # TelemetryFrame packed struct + buildPacket()
│   │   ├── lora.h/cpp             # SX1278 init + sendPacket()
│   │   └── gps.h/cpp              # TinyGPS++ wrapper
│   ├── ground_station/
│   │   ├── ground_station.ino     # LoRa RX -> CSV over USB, USB cmd -> LoRa TX
│   │   └── config.h               # Pin definitions
│   └── cam_recorder/
│       └── cam_recorder.ino       # OV2640 + SD -> AVI file (MJPEG, 30fps, 640x480)
│
└── resources/
    └── map/
        ├── map.html               # Leaflet map with QWebChannel bridge
        └── leaflet/               # Leaflet 1.9.4 (bundled, no CDN)
            ├── leaflet.css
            └── leaflet.js
```

---

## Desktop: Data Pipeline

The telemetry data flows through the desktop application in a unidirectional chain:

```
USB Serial            SerialLink            PacketParser          TelemetryStore
(ground st)           .onReadyRead          .onRawPacket          .onFrameReady
    │                     │                     │                     │
    │  lines split on \n  │                     │                     │
    ├────────────────────►│   $ALID,...*XX\n    │                     │
    │                     ├────────────────────►│  TelemetryFrame     │
    │                     │                     ├────────────────────►│
    │                     │                     │                     │
    │                     │               validate preamble           │  duplicate detection
    │                     │               validate XOR checksum       │  gap detection
    │                     │               parse 20 CSV fields         │  attitude filter
    │                     │                     │                     │  history buffer
    │                     │                     │                     │
    │                     │                     │               ┌─────┴──────┐
    │                     │                     │               ▼            ▼
    │                     │                     │        currentFrame    historyUpdated
    │                     │                     │        Changed         │
    │                     │                     │           │            │
    │                     │                     │           ▼            ▼
    │                     │                     │     MainWindow     MapWidget
    │                     │                     │     .onFrameReady   .appendPosition
    │                     │                     │           │
    │                     │                     │     ┌─────┼──────┐
    │                     │                     │     ▼     ▼      ▼
    │                     │                     │  Tele.   Env.   Attitude
    │                     │                     │  Panel   Panel   Widget
    │                     │                     │  7 str.  3 str.  3D Qt3D
    │                     │                     │
    │                     │               parseError ──► MainWindow lambda
    │                     │                                    │
    │                     │                               MissionLog
```

### Signal Wiring

```
SerialLink::rawPacketReceived ──────► PacketParser::onRawPacket
                                         │
                                    PacketParser::frameReady ──► TelemetryStore::onFrameReady
                                    PacketParser::parseError ──► MainWindow -> MissionLog
                                         │
                                    TelemetryStore::currentFrameChanged ──► MainWindow::onFrameReady
                                         │                    ├── TelemetryPanel::onFrameUpdate
                                         │                    ├── EnvironmentPanel::onFrameUpdate
                                         │                    ├── AttitudeWidget::onFrameUpdate
                                         │                    ├── MissionLogger::onFrameReady
                                         │                    └── MapWidget::updatePosition
                                         │
                                    TelemetryStore::historyUpdated ──► MapWidget::appendPosition
                                    TelemetryStore::statsUpdated ────► TelemetryPanel::onStatsUpdate
                                    TelemetryStore::newEvent ────────► MainWindow -> MissionLog
```

### Attitude Estimation (TelemetryStore)

A complementary filter fuses accelerometer and gyroscope:

```
roll_est  = alpha * (roll_est  + gyroX * dt) + (1-alpha) * atan2(accelY, accelZ)
pitch_est = alpha * (pitch_est + gyroY * dt) + (1-alpha) * atan2(-accelX, sqrt(accelY^2+accelZ^2))
yaw       = yaw + gyroZ * dt   (gyro-only, no magnetometer)
```

alpha = 0.98, heavily weighted toward gyro integration for smoothness.

---

## Desktop: Command Pipeline

Commands flow in reverse (desktop to payload):

```
Desktop UI              Ground Station            Flight Computer           Camera
[Cam->Start]            serialEvent()             loop() after TX
    │                        │                         │
    ├─ SerialLink            │                         │
    │  .sendCommand          │                         │
    │  ("$CAMSTART")         │                         │
    │      │                 │                         │
    │      ├─ USB Serial ───►│                         │
    │      │  write + "\n"   │                         │
    │                        ├─ forwardCommandToLoRa() │
    │                        │  [BB 66 4D 01 xor]      │
    │                        │      │                  │
    │                        │      ├─ LoRa TX ───────►│
    │                        │      │   5 bytes        │
    │                        │                         ├─ parsePacket()
    │                        │                         │  sync match?
    │                        │                         │  cmd=0x01
    │                        │                         ├─ digitalWrite
    │                        │                         │  (CAM_TRIGGER,
    │                        │                         │   HIGH)
    │                        │                         │      │
    │                        │                         │      ├─ GPIO12
    │                        │                         │      │  rising edge
    │                        │                         │      ▼
    │                        │                         │  cam_recorder
    │                        │                         │  startRecording()
    │                        │                         │  AVI to SD @30fps
    │                        │                         │
    │<─── USB status ────────┤                         │
    │  "$CMD,FWD,OK,01*5F"   │                         │
    │                        │                         │
    └─ toolbar: "REC"        │                         │
       indicator turns red   │                         │
```

---

## Binary Protocol Reference

### Telemetry Packet (82 bytes, flight computer -> ground station)

```
Offset  Size  Field          Description
──────  ────  ─────          ───────────
0       3     Sync           [0xAA, 0x55, 0x4D]
3       1     PayloadLen     0x4D (77)
4       4     sequenceNum    Incremented each loop
8       4     timeS          Mission elapsed seconds
12      4     latitude       Decimal degrees
16      4     longitude      Decimal degrees
20      4     gpsAltitude    Meters AMSL
24      4     gpsSpeed       m/s
28      1     satellites     GPS fix satellite count
29      4     baroAltitude   Meters (derived from pressure)
33      4     pressure       hPa
37      4     temperature    C
41      4     humidity       %RH
45      4     accelX         m/s^2
49      4     accelY         m/s^2
53      4     accelZ         m/s^2
57      4     gyroX          deg/s
61      4     gyroY          deg/s
65      4     gyroZ          deg/s
69      4     snr            LoRa SNR (filled by ground station)
73      2     rssi           LoRa RSSI in dBm (filled by ground station)
75      2     batteryMV      mV (0-4200)
77      1     valid          1 = GPS fix valid
78      1     spare1         Reserved
79      2     spare2         Reserved
───     ───   ─────          ───────────
81      1     Checksum       XOR of bytes 0..80 (inclusive)
```

### Command Packet (5 bytes, desktop -> flight computer)

```
Offset  Size  Field        Description
──────  ────  ─────        ───────────
0       1     Sync0        0xBB
1       1     Sync1        0x66
2       1     Sync2        0x4D
3       1     Cmd          0x01=START_CAMERA, 0x02=STOP_CAMERA
4       1     Checksum     XOR of bytes 0..3
```

### USB Serial Format (ground station -> desktop)

```
$ALID,seq,time,lat,lon,gpsAlt,gpsSpd,sats,baroAlt,press,temp,hum,
 ax,ay,az,gx,gy,gz,battMV,rssi,snr*XX\n
```

NMEA-style: `$` prefix, `,` delimited, `*XX` XOR checksum (hex), `\n` terminated.

---

## Desktop UI Walkthrough

### Menus

| Menu | Action | Shortcut | Description |
|------|--------|----------|-------------|
| **File** | Connect -> Serial Port... | Ctrl+O | Open ConnectionDialog, select port/baud |
| | Disconnect | -- | Close serial port |
| | Save Log As... | Ctrl+S | Export full history to CSV |
| | Quit | Ctrl+Q | Exit application |
| **Simulation** | Start Simulation | -- | Generate synthetic telemetry at 1 Hz |
| | Stop Simulation | -- | Stop synthetic data |
| **Camera** | Start Recording | Ctrl+R | Send $CAMSTART to start AVI recording |
| | Stop Recording | -- | Send $CAMSTOP |
| **Help** | About | -- | Version and description |

### Toolbar

```
| (dot) Connected  |  Pkts: 142  |  Time: 00:02:22  |  Batt: 4.12V  |  REC OFF |
```

- Status: grey "Disconnected", blue "Connected", red "Simulation"
- Packet count, elapsed time, battery voltage, camera recording indicator

### Dock Widgets

| Dock | Tabs | Content |
|------|------|---------|
| Left (tabbed) | Telemetry | 7 strip charts: GPS Alt (m), Baro Alt (m), Speed (km/h), Distance (km), RSSI (dBm), SNR (dB), Battery (V) |
| | Environment | 3 strip charts: Temperature (C), Humidity (%RH), Pressure (hPa) |
| Right (single) | Attitude | Qt3D satellite model rotated by roll/pitch/yaw + numeric labels |
| Bottom (single) | Mission Log | Color-coded event log with auto-scroll, copy, clear |

**Central widget**: Leaflet map (QWebEngineView) with OSM tiles, red payload marker, blue home marker, red polyline flight path.

---

## Firmware: Flight Computer

### 1 Hz Main Loop

```
loop()
│
├─ readBME280()         -> pressure, temp, humidity
├─ readMPU6050()        -> accel (m/s^2), gyro (deg/s)
├─ readGPS()            -> lat, lon, alt (m), speed (m/s), sats
├─ readBatteryMV()      -> ADC -> mV (divider ratio 2.0)
│
├─ buildPacket()        -> [AA 55 4D] [4D] [77-byte frame] [xor]
├─ LoRa TX              -> 433 MHz, SF12, 125 kHz, 17 dBm
├─ logToSD()            -> raw binary to SD card
│
├─ LoRa.parsePacket()   -> listen for 5-byte commands
│   └─ if [BB 66 4D] matched:
│       ├─ 0x01 -> digitalWrite(CAM_TRIGGER, HIGH)
│       └─ 0x02 -> digitalWrite(CAM_TRIGGER, LOW)
│
└─ delay(remaining_ms)  -> maintain 1 Hz cadence
```

### Barometric Altitude

```
altitude_m = 44330 * (1 - (P_hPa / 1013.25)^(1/5.255))
```

---

## Firmware: Ground Station

```
loop()
│
├─ LoRa.parsePacket()
│   └─ if 82 bytes received:
│       ├─ Validate sync: [0xAA, 0x55, 0x4D]
│       ├─ Validate length: 0x4D
│       ├─ Validate XOR checksum
│       ├─ Deserialize TelemetryFrame
│       ├─ Inject LoRa.packetRssi() / LoRa.packetSnr()
│       └─ forwardAsCSV() -> Serial.print("$ALID,...*XX\n")
│
└─ (repeats, non-blocking)

serialEvent()
│
├─ Buffer chars until '\n'
├─ "$CAMSTART" -> forwardCommandToLoRa(0x01)
├─ "$CAMSTOP"  -> forwardCommandToLoRa(0x02)
```

### Status LEDs

| LED | GPIO | Meaning |
|-----|------|---------|
| Green | 26 | System ready |
| Blue | 25 | Flashes on valid packet |
| Red | 27 | Lights during command TX |

---

## Firmware: Camera Recorder

### AVI File Structure

```
RIFF + AVI
├── LIST hdrl
│   ├── avih (main header, 30 fps, VGA)
│   └── LIST strl
│       ├── strh (stream: MJPG, rate=30, scale=1)
│       └── strf (bitmap: 640x480, 24bpp)
├── LIST movi
│   └── 00dc ... 00dc  (MJPEG frame chunks)
└── idx1 (index of all chunks, patched at stop)
```

- Resolution: 640 x 480 (VGA), Codec: MJPEG, Framerate: 30 FPS
- Quality: 10 (OV2640 compression), Max: ~1 hour (108k frames)

### Trigger

- GPIO12 rising edge toggles recording
- Auto-stops at 4 GB file size
- Index in PSRAM (up to 108,000 entries)

---

## Build & Deploy

### Desktop Application

```bat
:: Configure (one-time)
cmake -B build -G "Visual Studio 18 2026" -A x64

:: Build
cmake --build build --config Release

:: Deploy (copies Qt DLLs + VC redist)
C:\Qt\6.8.2\msvc2022_64\bin\windeployqt6.exe build/Release/AlIdrisiMControl.exe --release --compiler-runtime
```

**Output**: `build/Release/AlIdrisiMControl.exe` + 25 Qt DLLs + QtWebEngineProcess.exe

### Firmware (Arduino IDE)

| Firmware | Board | Partition Scheme |
|----------|-------|------------------|
| flight_computer | ESP32 Dev Module | Default |
| ground_station | ESP32 Dev Module | Default |
| cam_recorder | ESP32 Wrover Module | Huge APP (3MB No OTA/1MB SPIFFS) |

Required libraries: Adafruit BME280, Adafruit MPU6050, TinyGPSPlus, LoRa by Sandeep Mistry.

---

## Simulation Mode

Built-in simulator generates realistic telemetry without hardware:

- **Launch**: Marrakesh, Morocco (31.6295, -7.9811)
- **Ascent rate**: 5 m/s up to 30,000 m, burst at ~6,000 s (100 min)
- **Sensors**: standard atmosphere pressure/temp, GPS with noise (+-5m), IMU with noise, battery slowly draining from 4.2V
- **Start**: Simulation -> Start Simulation (toolbar turns red)

---

## Configuration Reference

### flight_computer/config.h

| Define | Default | Description |
|--------|---------|-------------|
| LORA_CS | 5 | LoRa SPI chip select |
| LORA_RST | 14 | LoRa reset pin |
| LORA_DIO0 | 2 | LoRa DIO0 (interrupt) |
| LORA_FREQ | 433.0 | Frequency in MHz |
| LORA_SF | 12 | Spreading factor (7-12) |
| LORA_BW | 125.0 | Bandwidth in kHz |
| LORA_CR | 5 | Coding rate (5 = 4/5) |
| LORA_SYNC_WORD | 0x12 | Network identifier |
| CAM_TRIGGER | 13 | Output to ESP32-CAM GPIO12 |
| LOOP_DELAY_MS | 1000 | Telemetry interval (ms) |
| BAT_PIN | 34 | Battery ADC input |
| BAT_DIVIDER_RATIO | 2.0 | Voltage divider factor |

### Desktop Home Position

Default: 31.6295, -7.9811 (Marrakesh, Morocco). Stored in QSettings after first run.
