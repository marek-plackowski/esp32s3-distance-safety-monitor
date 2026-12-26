# ESP32-S3 Distance Safety Monitor

[![Build & Test](https://github.com/marek-plackowski/esp32s3-distance-safety-monitor/actions/workflows/ci.yml/badge.svg)](https://github.com/marek-plackowski/esp32s3-distance-safety-monitor/actions/workflows/ci.yml)
![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-orange)
![C++](https://img.shields.io/badge/C%2B%2B-17-blue)
![Tests](https://img.shields.io/badge/Unity%20Tests-10%20passed-brightgreen)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A non-blocking embedded proximity safety monitor built on **ESP32-S3-DevKitC-1 (N16R8)** using **PlatformIO** and **C++**. The firmware cleanly separates pure, hardware-independent business logic (`lib/DistanceCore`) from thin Hardware Abstraction Layer (HAL) drivers (`src/`), enabling fast host-side unit testing with **Unity** and automated **GitHub Actions CI**.

---

## Demo & Prototype

<!-- Drag and drop your trimmed demo MP4 video directly here in the GitHub web editor -->
*Demo video coming soon — shows live transitions across SAFE, WARNING, and DANGER zones with hysteresis, proximity bar, and synchronized LED/buzzer alerts.*

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/hardware-2.jpg" alt="ESP32-S3 Distance Safety Monitor — Front View" width="100%" />
      <br /><sub><b>Front view:</b> MH-FMD buzzer, 1.3" SSD1306 OLED, traffic-light LEDs, HC-SR04P</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/hardware-1.jpg" alt="ESP32-S3 Distance Safety Monitor — Top View" width="100%" />
      <br /><sub><b>Top view:</b> ESP32-S3-DevKitC-1 N16R8 wired to breadboard modules</sub>
    </td>
  </tr>
</table>

---

## Key Engineering Highlights

* **Clean Layered Architecture:** All filtering, hysteresis, and alert timing logic lives in `lib/DistanceCore` with zero `<Arduino.h>` dependencies and zero dynamic heap allocation.
* **Host-Side Unit Testing:** 10 deterministic Unity tests (`pio test -e native`) verify sliding-window median spike rejection, threshold boundaries, asymmetric hysteresis bands, timeout handling, and `uint32_t millis()` rollover safety.
* **Non-Blocking Scheduling:** Ultrasonic pings (`70 ms` cadence), crisp LED/buzzer alert rhythms, and `128x64` OLED UI updates (`200 ms` cadence or instant on zone change) run without `delay()` in `loop()`.
* **Safety-First Asymmetric Hysteresis:** Approaching an obstacle escalates immediately at `15.0 cm` / `5.0 cm`; receding requires clearing an extra `+0.5 cm` band to eliminate LED and buzzer chatter near zone borders.
* **Hardware-Aware Driver Design:**
  * **HC-SR04P (3.3 V):** Wide-voltage ultrasonic sensor powered directly from 3.3 V to keep ESP32-S3 GPIO inputs safe without level shifting; 3-timeout debouncing suppresses flicker on missed echoes.
  * **MH-FMD Passive Buzzer (PNP, Active-LOW):** Driven via hardware **LEDC PWM** (compatible with both Arduino-ESP32 Core 2.x and 3.x), detaching PWM and forcing `HIGH` when silent to cut off coil current completely.
  * **SSD1306 OLED (100 kHz I2C):** Full-framebuffer U8g2 rendering clocked at `100 kHz` for reliable breadboard signal integrity.

---

## System Architecture

```mermaid
flowchart LR
    subgraph HAL_IN["HAL — Input (src/)"]
        US["UltrasonicDriver<br/>HC-SR04P (TRIG/ECHO)"]
    end

    subgraph CORE["Pure C++ Logic (lib/DistanceCore/)"]
        MF["MedianFilter<br/>5-sample ring buffer"]
        SM["SafetyMonitor<br/>State Machine + Hysteresis<br/>+ Rollover-Safe Scheduler"]
    end

    subgraph HAL_OUT["HAL — Outputs (src/)"]
        LED["LedIndicatorDriver<br/>R / Y / G Traffic Light"]
        BUZ["BuzzerDriver<br/>LEDC PWM (Active-LOW PNP)"]
        OLED["OledDisplayDriver<br/>SSD1306 128x64 (U8g2 I2C)"]
    end

    US -->|"raw cm (every 70 ms)"| MF
    MF -->|"filtered cm"| SM
    SM -->|"MonitorOutputs"| LED
    SM -->|"freqHz + active"| BUZ
    SM -->|"zone + distance + flash"| OLED
```

---

## Safety Zones & Alert Behavior

| Zone | Entry Condition (Approach) | Exit Condition (Receding) | LED Indicator | Buzzer (LEDC PWM) | OLED Banner |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **SAFE** | `> 15.0 cm` | `<= 15.0 cm` | Green (steady) | Silent (`HIGH` idle) | `SAFE DISTANCE` |
| **WARNING** | `5.0 – 15.0 cm` | `> 15.5 cm` (to SAFE) or `< 5.0 cm` (to DANGER) | Yellow (blinks with buzzer) | `1000 Hz` (`150 ms ON / 350 ms OFF`) | `! WARNING !` (inverted) |
| **DANGER** | `< 5.0 cm` | `>= 5.5 cm` (to WARNING) | Red (blinks with buzzer) | `2400 Hz` (`80 ms ON / 80 ms OFF`) | `!!! DANGER !!!` (flashing) |
| **OUT_OF_RANGE** | 3 consecutive timeouts (`25 ms`) or `> 400 cm` | Valid echo `0 – 400 cm` | All OFF | Silent (`HIGH` idle) | `OUT OF RANGE` |

---

## Hardware & Pinout

All pin assignments and bus parameters are centralized in [`include/PinConfig.h`](include/PinConfig.h).

| Component | Module Pin | ESP32-S3 GPIO | Power / Notes |
| :--- | :--- | :--- | :--- |
| **Traffic-Light LED Module** | `R` / `Y` / `G` | `GPIO 4` / `5` / `6` | Active-HIGH, common `GND` |
| **1.3" SSD1306 OLED (I2C)** | `SDA` / `SCK (SCL)` | `GPIO 8` / `9` | `3.3 V`, Hardware I2C @ `100 kHz` |
| **HC-SR04P Ultrasonic Sensor** | `TRIG` / `ECHO` | `GPIO 15` / `16` | `3.3 V` (wide-voltage `P` variant) |
| **MH-FMD Passive Buzzer** | `I/O (SIG)` | `GPIO 17` | `3.3 V`, PNP Active-LOW (`HIGH` = silent) |

### Wiring Diagram

<p align="center">
  <img src="docs/esp32s3-distance-safety-monitor.png" alt="ESP32-S3 Distance Safety Monitor Wiring Diagram" width="460" />
</p>

---

## Project Structure

```text
├── .github/workflows/
│   └── ci.yml                               # Automated native tests + ESP32-S3 build
├── docs/
│   ├── esp32s3-distance-safety-monitor.png  # Wiring diagram (Cirkit Designer)
│   ├── hardware-1.jpg                       # Breadboard prototype (top view)
│   └── hardware-2.jpg                       # Breadboard prototype (front view)
├── include/
│   └── PinConfig.h                          # Central GPIO & I2C clock definitions
├── lib/DistanceCore/                        # Hardware-independent C++ logic
│   ├── MedianFilter.{h,cpp}                 # Stack-allocated 5-sample median filter
│   └── SafetyMonitor.{h,cpp}                # Zone state machine, hysteresis & scheduler
├── src/                                     # ESP32-S3 HAL drivers & entry point
│   ├── UltrasonicDriver.{h,cpp}             # HC-SR04P trigger/echo pulse driver
│   ├── LedIndicatorDriver.{h,cpp}           # 3-LED status indicator driver
│   ├── BuzzerDriver.{h,cpp}                 # Hardware LEDC PWM driver (Core 2.x/3.x)
│   ├── OledDisplayDriver.{h,cpp}            # 128x64 U8g2 UI with proximity bar
│   └── main.cpp                             # Non-blocking application loop
├── test/                                    # Host-side Unity unit test suites
│   ├── test_median_filter/                  # 3 tests (window, spike rejection, reset)
│   └── test_safety_monitor/                 # 7 tests (thresholds, hysteresis, timing, rollover)
├── platformio.ini                           # ESP32-S3 N16R8 + native test configuration
└── LICENSE                                  # MIT License
```

---

## Getting Started

### Prerequisites

* [PlatformIO Core (CLI)](https://platformio.org/) or CLion / VS Code with the PlatformIO plugin
* A C++ host compiler (`g++` / MinGW) for running native unit tests without hardware

### Run Native Unit Tests (No Hardware Required)

```bash
pio test -e native
```

### Build, Flash & Monitor (ESP32-S3-DevKitC-1)

```bash
pio run -e esp32-s3-devkitc-1 --target upload
pio device monitor -b 115200
```

Sample UART output (logs only boot events and zone transitions):

```text
[BOOT] ESP32-S3 Distance Safety Monitor starting...
[BOOT] System ready.
[ZONE] OUT_OF_RANGE -> SAFE (21.4 cm)
[ZONE] SAFE -> WARNING (14.4 cm)
[ZONE] WARNING -> DANGER (4.2 cm)
[ZONE] DANGER -> WARNING (6.4 cm)
[ZONE] WARNING -> SAFE (16.4 cm)
```

---

## License

This project is licensed under the [MIT License](LICENSE).