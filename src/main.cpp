/**
 * @file main.cpp
 * @brief Application entry point wiring DistanceCore logic to ESP32-S3 HAL drivers.
 */

#include <Arduino.h>

#include "BuzzerDriver.h"
#include "LedIndicatorDriver.h"
#include "MedianFilter.h"
#include "OledDisplayDriver.h"
#include "PinConfig.h"
#include "SafetyMonitor.h"
#include "UltrasonicDriver.h"

namespace {

constexpr uint32_t kMeasureIntervalMs      = 70UL;  ///< Min gap between HC-SR04P pings [ms].
constexpr uint32_t kDisplayIntervalMs      = 200UL; ///< OLED UI refresh cadence [ms].
constexpr uint8_t  kMaxConsecutiveTimeouts = 3U;    ///< Missed echoes before OUT_OF_RANGE.

// Pure logic components (hardware-independent)
MedianFilter  medianFilter;
SafetyMonitor safetyMonitor;

// Hardware Abstraction Layer (HAL) drivers
UltrasonicDriver   ultrasonic(PinConfig::ULTRASONIC_TRIG, PinConfig::ULTRASONIC_ECHO);
LedIndicatorDriver ledIndicator(PinConfig::LED_RED, PinConfig::LED_YELLOW, PinConfig::LED_GREEN);
BuzzerDriver       buzzer(PinConfig::BUZZER_SIG, /*activeLow=*/true);
OledDisplayDriver  oled(PinConfig::OLED_SDA, PinConfig::OLED_SCL, PinConfig::OLED_I2C_CLOCK_HZ);

// Non-blocking scheduler state
uint32_t   lastMeasureMs       = 0UL;
uint32_t   lastDisplayMs       = 0UL;
uint8_t    consecutiveTimeouts = 0U;
SafetyZone lastLoggedZone      = SafetyZone::OUT_OF_RANGE;
bool       dangerFlashInvert   = true;

/** @brief Logs safety zone transitions to UART without spamming the console. */
void logZoneTransition(const MonitorOutputs& out) {
    if (out.zone == lastLoggedZone) {
        return;
    }

    if (out.distanceCm < 0.0f) {
        Serial.printf("[ZONE] %s -> %s (no echo)\n",
                      SafetyMonitor::zoneToString(lastLoggedZone),
                      SafetyMonitor::zoneToString(out.zone));
    } else {
        Serial.printf("[ZONE] %s -> %s (%.1f cm)\n",
                      SafetyMonitor::zoneToString(lastLoggedZone),
                      SafetyMonitor::zoneToString(out.zone),
                      out.distanceCm);
    }

    lastLoggedZone = out.zone;
}

} // namespace

void setup() {
    // Silence active-LOW PNP buzzer first to prevent boot clicks/hum.
    buzzer.begin();
    ledIndicator.begin();
    ultrasonic.begin();

    Serial.begin(115200);
    delay(300);
    Serial.println("\n[BOOT] ESP32-S3 Distance Safety Monitor starting...");

    oled.begin();

    const uint32_t nowMs = millis();
    medianFilter.reset();
    safetyMonitor.begin(nowMs);
    lastMeasureMs = nowMs;
    lastDisplayMs = nowMs;

    Serial.println("[BOOT] System ready.");
}

void loop() {
    const uint32_t nowMs = millis();
    bool zoneChanged = false;

    // 1. Periodic ultrasonic distance sampling (non-blocking cadence)
    if (nowMs - lastMeasureMs >= kMeasureIntervalMs) {
        lastMeasureMs = nowMs;
        const SafetyZone prevZone = safetyMonitor.getZone();
        const float rawDistanceCm = ultrasonic.measureDistanceCm();

        if (rawDistanceCm < 0.0f) {
            if (consecutiveTimeouts < kMaxConsecutiveTimeouts) {
                ++consecutiveTimeouts;
            }
            if (consecutiveTimeouts >= kMaxConsecutiveTimeouts) {
                medianFilter.reset();
                safetyMonitor.updateDistance(-1.0f, nowMs);
            } else {
                safetyMonitor.tick(nowMs);
            }
        } else {
            consecutiveTimeouts = 0U;
            medianFilter.addSample(rawDistanceCm);
            safetyMonitor.updateDistance(medianFilter.getMedian(), nowMs);
        }

        zoneChanged = (safetyMonitor.getZone() != prevZone);
    } else {
        // 2. Keep buzzer cadence crisp between sensor pings
        safetyMonitor.tick(nowMs);
    }

    // 3. Apply immediate hardware outputs (LEDs + LEDC buzzer)
    const MonitorOutputs outputs = safetyMonitor.getOutputs();
    ledIndicator.apply(outputs.ledRed, outputs.ledYellow, outputs.ledGreen);
    buzzer.apply(outputs.buzzerActive, outputs.buzzerFreqHz);
    logZoneTransition(outputs);

    // 4. Refresh OLED display on zone change or periodic UI tick
    if (zoneChanged || (nowMs - lastDisplayMs >= kDisplayIntervalMs)) {
        lastDisplayMs = nowMs;
        if (outputs.zone == SafetyZone::DANGER) {
            dangerFlashInvert = !dangerFlashInvert;
        } else {
            dangerFlashInvert = true;
        }
        oled.render(outputs, dangerFlashInvert);
    }
}