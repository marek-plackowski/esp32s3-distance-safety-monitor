# ESP32-S3 Distance Safety Monitor

[![Build & Test](https://github.com/marek-plackowski/esp32s3-distance-safety-monitor/actions/workflows/ci.yml/badge.svg)](https://github.com/marek-plackowski/esp32s3-distance-safety-monitor/actions/workflows/ci.yml)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-orange)](platformio.ini)
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue)](lib/DistanceCore)
[![Tests](https://img.shields.io/badge/Unity%20Tests-10%20passed-brightgreen)](test)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Non-blocking ultrasonic proximity safety monitor with a 1.3" SSD1306 OLED interface, synchronized traffic-light LEDs, and LEDC PWM buzzer alerts, written in modern C++17 using PlatformIO and the Arduino framework.

## Key Features

- **Hardware-Agnostic Core Architecture:** Cleanly decouples pure signal processing and safety logic (`MedianFilter`, `SafetyMonitor` in `lib/DistanceCore`) from thin ESP32-S3 HAL drivers (`src/`) with zero `<Arduino.h>` dependencies and zero dynamic heap allocation.
- **Spike-Rejecting Median Filter:** Uses a stack-allocated 5-sample sliding ring buffer to eliminate single-echo ultrasonic glitches without introducing noticeable lag.
- **Safety-First Asymmetric Hysteresis:** Escalates immediately as an obstacle approaches (`<= 15.0 cm` / `< 5.0 cm`), while requiring an extra `+0.5 cm` retreat band to de-escalate — eliminating LED, OLED, and buzzer chatter near zone boundaries.
- **Non-Blocking Scheduling:** Ultrasonic pings (`70 ms` cadence), synchronized LED/buzzer alert rhythms, and OLED redraws (`200 ms` cadence or instant on zone change) run with `uint32_t` `millis()` rollover safety and zero `delay()` calls in `loop()`.
- **Hardware-Aware Driver Design:** Supports 3.3 V wide-voltage `HC-SR04P` with 3-timeout debouncing, Active-LOW PNP passive buzzer via hardware LEDC PWM (detaching PWM and forcing `HIGH` when silent to cut off coil current), and `100 kHz` I2C full-framebuffer OLED rendering.
- **Native Unit Tests & CI:** Includes 10 host-side Unity unit tests (`pio test -e native`) and an automated GitHub Actions pipeline that runs unit tests and compiles the ESP32-S3 firmware on every push and pull request.

## Hardware & Pinout

Built for **ESP32-S3-WROOM-1 N16R8 (16 MB Flash, 8 MB Octal PSRAM)** *(configured via the `esp32-s3-devkitc-1` PlatformIO environment)*. All pin assignments and bus parameters are centralized in [`include/PinConfig.h`](include/PinConfig.h).

| Component | Pin / Signal | ESP32-S3 GPIO | Notes |
| :--- | :--- | :---: | :--- |
| Red LED | `R` (Anode +) | `GPIO 4` | Traffic-light LED module (Active-HIGH, built-in resistors) |
| Yellow LED | `Y` (Anode +) | `GPIO 5` | Traffic-light LED module (Active-HIGH, built-in resistors) |
| Green LED | `G` (Anode +) | `GPIO 6` | Traffic-light LED module (Active-HIGH, built-in resistors) |
| 1.3" SSD1306 OLED | `SDA` | `GPIO 8` | Hardware I2C data (`100 kHz` clock) |
| 1.3" SSD1306 OLED | `SCK (SCL)` | `GPIO 9` | Hardware I2C clock (`100 kHz` clock) |
| HC-SR04P Sensor | `TRIG` | `GPIO 15` | `10 µs` trigger pulse every `70 ms` |
| HC-SR04P Sensor | `ECHO` | `GPIO 16` | Wide-voltage `P` variant powered at `3.3 V` (no level shifter needed) |
| MH-FMD Passive Buzzer | `I/O (SIG)` | `GPIO 17` | Hardware LEDC PWM, PNP Active-LOW (`HIGH` = silent) |
| All Modules | `VCC` / `GND` | `3V3` / `GND` | Shared 3.3 V logic rail and common ground |

### Wiring Diagram

<p align="center">
  <img src="docs/esp32s3-distance-safety-monitor.png" alt="ESP32-S3 Distance Safety Monitor Wiring Diagram" width="460" />
  <br />
  <sub><b>Cirkit Designer wiring diagram:</b> ESP32-S3-DevKitC-1 connected to HC-SR04P, 1.3" SSD1306 I2C OLED, traffic-light LED module, and MH-FMD passive buzzer over a shared 3.3 V / GND breadboard rail.</sub>
</p>

### Hardware Setup

| Prototype (Front View) | Prototype (Top View) |
| :---: | :---: |
| ![Hardware Front](docs/hardware-2.jpg) | ![Hardware Top](docs/hardware-1.jpg) |

### Hardware Demo

**Close-up demo (18 s)** — full cycle across `SAFE` → `DANGER` → `WARNING` → `SAFE`, showing the live distance readout, OLED proximity bar, inverted/flashing zone banners, and synchronized LED/buzzer alert rhythms:

https://github.com/user-attachments/assets/fb773a2b-94ef-4c39-a1e3-9f0da6e71e61

<details>
<summary><b>Bench setup &amp; live UART logs demo (30 s, wide view)</b> — obstacle approach/retreat with real-time <code>[ZONE]</code> transition logs streaming in CLion</summary>

https://github.com/user-attachments/assets/6a60f721-3b8e-45d9-925b-2db2f7317918

</details>

## Signal Processing, Safety Zones & Hysteresis

Ultrasonic sensors naturally exhibit small measurement jitter (±0.2–0.4 cm) and occasional missed echoes. To keep alerts deterministic and stable without sacrificing reaction speed, raw distance readings pass through a three-stage pipeline in `lib/DistanceCore`:

1. **5-Sample Median Filter (`MedianFilter`):** Buffers the last 5 readings in a fixed-size, stack-allocated ring buffer and outputs the median, rejecting isolated acoustic spikes while preserving fast step responses.
2. **3-Timeout Debouncing (`SafetyMonitor`):** A single missed echo (`25 ms` timeout) does not immediately blank the display; the monitor transitions to `OUT_OF_RANGE` only after **3 consecutive timeouts** (or distances `> 400 cm`).
3. **Asymmetric `+0.5 cm` Hysteresis:**
   - **Approaching (Safety-First):** Escalation triggers immediately at the nominal thresholds (`<= 15.0 cm` enters `WARNING`, `< 5.0 cm` enters `DANGER`).
   - **Receding (Anti-Chatter Deadband):** Returning to a safer zone requires moving `+0.5 cm` past the threshold (`>= 5.5 cm` exits `DANGER` to `WARNING`, `> 15.5 cm` exits `WARNING` to `SAFE`).

| Zone | Entry (Approach) | Exit (Receding) | LED Indicator | Buzzer (LEDC PWM) | OLED UI |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **SAFE** | `> 15.0 cm` | `<= 15.0 cm` | Green (steady) | Silent (`HIGH` idle) | `SAFE DISTANCE` (`Clear - No hazard`) |
| **WARNING** | `5.0 – 15.0 cm` | `> 15.5 cm` (SAFE) / `< 5.0 cm` (DANGER) | Yellow (blinks with buzzer) | `1000 Hz` (`150 ms ON / 350 ms OFF`) | `! WARNING !` (`Too close - Caution`) |
| **DANGER** | `< 5.0 cm` | `>= 5.5 cm` (WARNING) | Red (blinks with buzzer) | `2400 Hz` (`80 ms ON / 80 ms OFF`) | `!!! DANGER !!!` (`STOP! Critical zone`) |
| **OUT_OF_RANGE** | 3 timeouts (`25 ms`) or `> 400 cm` | Valid echo `0 – 400 cm` | All OFF | Silent (`HIGH` idle) | `OUT OF RANGE` |

### State Machine Diagram

```mermaid
stateDiagram-v2
    [*] --> OUT_OF_RANGE : boot
    OUT_OF_RANGE --> SAFE : valid > 15.0 cm
    OUT_OF_RANGE --> WARNING : valid 5.0–15.0 cm
    OUT_OF_RANGE --> DANGER : valid < 5.0 cm

    SAFE --> WARNING : <= 15.0 cm
    WARNING --> SAFE : > 15.5 cm (+0.5 cm hysteresis)
    WARNING --> DANGER : < 5.0 cm
    DANGER --> WARNING : >= 5.5 cm (+0.5 cm hysteresis)

    SAFE --> OUT_OF_RANGE : 3 timeouts / > 400 cm
    WARNING --> OUT_OF_RANGE : 3 timeouts / > 400 cm
    DANGER --> OUT_OF_RANGE : 3 timeouts / > 400 cm
```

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

## Project Structure

```text
esp32s3-distance-safety-monitor/
├── .github/
│   └── workflows/
│       └── ci.yml                             # GitHub Actions: native tests + ESP32-S3 build
├── docs/
│   ├── esp32s3-distance-safety-monitor.png    # Wiring diagram (Cirkit Designer)
│   ├── hardware-1.jpg                         # Physical prototype (top view)
│   └── hardware-2.jpg                         # Physical prototype (front view)
├── include/
│   └── PinConfig.h                            # Central GPIO & I2C clock definitions
├── lib/
│   └── DistanceCore/
│       ├── MedianFilter.h                     # 5-sample median filter interface
│       ├── MedianFilter.cpp                   # Stack-allocated ring-buffer median filter
│       ├── SafetyMonitor.h                    # SafetyZone enum, config & FSM interface
│       └── SafetyMonitor.cpp                  # Hysteresis, debouncing & alert scheduler
├── src/
│   ├── main.cpp                               # Non-blocking loop, UART logs & driver orchestration
│   ├── UltrasonicDriver.h                     # HC-SR04P driver interface
│   ├── UltrasonicDriver.cpp                   # Trigger/echo pulse measurement
│   ├── LedIndicatorDriver.h                   # 3-LED status indicator interface
│   ├── LedIndicatorDriver.cpp                 # Traffic-light GPIO output control
│   ├── BuzzerDriver.h                         # Passive buzzer driver interface
│   ├── BuzzerDriver.cpp                       # Hardware LEDC PWM driver (Core 2.x & 3.x)
│   ├── OledDisplayDriver.h                    # SSD1306 OLED UI driver interface
│   └── OledDisplayDriver.cpp                  # 128x64 U8g2 rendering with proximity bar
├── test/
│   ├── test_median_filter/
│   │   └── test_median_filter.cpp             # Native Unity tests (3 test cases)
│   └── test_safety_monitor/
│       └── test_safety_monitor.cpp            # Native Unity tests (7 test cases)
├── LICENSE                                    # MIT License
├── platformio.ini                             # ESP32-S3 N16R8 & native test environments
└── README.md
```

## Getting Started

1. Clone the repository:
   ```bash
   git clone https://github.com/marek-plackowski/esp32s3-distance-safety-monitor.git
   cd esp32s3-distance-safety-monitor
   ```
2. Open the project folder in **CLion** (with PlatformIO plugin) or **VS Code**.
3. Build and upload the firmware to the ESP32-S3 board:
   ```bash
   pio run -e esp32-s3-devkitc-1 --target upload
   ```
4. Open the Serial Monitor at **115200 baud** to observe boot diagnostics and zone transition logs:
   ```bash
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

## Running Unit Tests

Because `DistanceCore` (`MedianFilter` and `SafetyMonitor`) has no dependency on `<Arduino.h>`, all 10 unit tests run directly on your computer using PlatformIO's `native` environment and the **Unity** framework (requires a host C++ compiler such as `g++` / MinGW):

```bash
pio test -e native
```

The test suite verifies:
- empty and partial sliding-window median calculations,
- single-sample ultrasonic spike rejection and ring-buffer overwrite/reset behavior,
- initial `OUT_OF_RANGE` state after startup,
- immediate zone escalation thresholds on approach (`15.0 cm` / `5.0 cm`),
- asymmetric `+0.5 cm` hysteresis deadbands preventing flicker on zone boundaries,
- handling of negative readings, timeouts, and distances `> 400 cm`,
- exact `WARNING` (`150/350 ms`) and `DANGER` (`80/80 ms`) alert timing,
- `uint32_t` `millis()` rollover safety across `UINT32_MAX`,
- zone-to-string formatting helpers.

## Future Improvements

- [x] Decouple signal filtering and safety FSM from `<Arduino.h>` to enable native unit testing in `test/`
- [x] Add automated GitHub Actions CI for host unit tests and ESP32-S3 firmware builds
- [x] Add Cirkit Designer wiring schematic, prototype photos, and demo videos
- [ ] Capture and document hardware timing waveforms (`TRIG`/`ECHO`, `100 kHz` I2C, LEDC PWM) using a logic analyzer

## License

This project is licensed under the [MIT License](LICENSE).