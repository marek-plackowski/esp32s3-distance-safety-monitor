/**
 * @file test_safety_monitor.cpp
 * @brief Native host-side Unity unit tests for SafetyMonitor.
 *
 * Run this suite individually without ESP32 hardware via:
 *   pio test -e native -f test_safety_monitor
 */

#include <unity.h>
#include <cstdint>

#include "SafetyMonitor.h"

void setUp(void) {}
void tearDown(void) {}

/** @brief Verifies safe default outputs immediately after begin(). */
void test_initial_state_is_out_of_range(void) {
    SafetyMonitor monitor;
    monitor.begin(0);

    const MonitorOutputs out = monitor.getOutputs();
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::OUT_OF_RANGE),
                            static_cast<uint8_t>(out.zone));
    TEST_ASSERT_FALSE(out.ledRed);
    TEST_ASSERT_FALSE(out.ledYellow);
    TEST_ASSERT_FALSE(out.ledGreen);
    TEST_ASSERT_FALSE(out.buzzerActive);
    TEST_ASSERT_EQUAL_UINT16(0, out.buzzerFreqHz);
}

/** @brief Verifies immediate zone escalation on exact approach boundaries (15 cm and 5 cm). */
void test_zone_thresholds_on_approach(void) {
    SafetyMonitor monitor;
    monitor.begin(0);

    // > 15.0 cm -> SAFE
    monitor.updateDistance(15.1f, 100);
    MonitorOutputs out = monitor.getOutputs();
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::SAFE),
                            static_cast<uint8_t>(out.zone));
    TEST_ASSERT_TRUE(out.ledGreen);
    TEST_ASSERT_FALSE(out.buzzerActive);

    // <= 15.0 cm -> WARNING
    monitor.updateDistance(15.0f, 200);
    out = monitor.getOutputs();
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::WARNING),
                            static_cast<uint8_t>(out.zone));
    TEST_ASSERT_TRUE(out.ledYellow);
    TEST_ASSERT_TRUE(out.buzzerActive);
    TEST_ASSERT_EQUAL_UINT16(1000, out.buzzerFreqHz);

    // Exact lower WARNING boundary (5.0 cm) remains WARNING.
    monitor.updateDistance(5.0f, 250);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::WARNING),
                            static_cast<uint8_t>(monitor.getZone()));

    // < 5.0 cm -> DANGER
    monitor.updateDistance(4.9f, 300);
    out = monitor.getOutputs();
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::DANGER),
                            static_cast<uint8_t>(out.zone));
    TEST_ASSERT_TRUE(out.ledRed);
    TEST_ASSERT_TRUE(out.buzzerActive);
    TEST_ASSERT_EQUAL_UINT16(2400, out.buzzerFreqHz);
}

/** @brief Verifies asymmetric hysteresis suppresses flickering when receding near thresholds. */
void test_hysteresis_prevents_flickering_on_boundaries(void) {
    SafetyMonitor monitor;
    monitor.begin(0);

    // Enter DANGER.
    monitor.updateDistance(4.5f, 100);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::DANGER),
                            static_cast<uint8_t>(monitor.getZone()));

    // Inside [5.0, 5.5) hysteresis band -> stays DANGER.
    monitor.updateDistance(5.4f, 200);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::DANGER),
                            static_cast<uint8_t>(monitor.getZone()));

    // Reaching >= 5.5 cm -> de-escalates to WARNING.
    monitor.updateDistance(5.5f, 300);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::WARNING),
                            static_cast<uint8_t>(monitor.getZone()));

    // Inside (15.0, 15.5] hysteresis band -> stays WARNING.
    monitor.updateDistance(15.5f, 400);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::WARNING),
                            static_cast<uint8_t>(monitor.getZone()));

    // Exceeding > 15.5 cm -> de-escalates to SAFE.
    monitor.updateDistance(15.6f, 500);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::SAFE),
                            static_cast<uint8_t>(monitor.getZone()));
}

/** @brief Verifies invalid/timeout readings silence alerts and clear all LEDs. */
void test_out_of_range_handles_negative_and_too_far_values(void) {
    SafetyMonitor monitor;
    monitor.begin(0);

    monitor.updateDistance(4.0f, 100);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::DANGER),
                            static_cast<uint8_t>(monitor.getZone()));

    // Timeout sentinel (-1.0f) -> OUT_OF_RANGE, buzzer silenced.
    monitor.updateDistance(-1.0f, 200);
    MonitorOutputs out = monitor.getOutputs();
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::OUT_OF_RANGE),
                            static_cast<uint8_t>(out.zone));
    TEST_ASSERT_FALSE(out.ledRed);
    TEST_ASSERT_FALSE(out.buzzerActive);

    // Distance beyond maxValidDistanceCm (400 cm) -> OUT_OF_RANGE.
    monitor.updateDistance(450.0f, 300);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SafetyZone::OUT_OF_RANGE),
                            static_cast<uint8_t>(monitor.getZone()));
}

/** @brief Verifies non-blocking WARNING buzzer and yellow LED cadence (150 ms ON / 350 ms OFF). */
void test_warning_buzzer_pattern_timing(void) {
    SafetyMonitor monitor;
    monitor.begin(0);

    monitor.updateDistance(10.0f, 1000);
    TEST_ASSERT_TRUE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_TRUE(monitor.getOutputs().ledYellow);

    // 1 ms before ON phase expires -> still active.
    monitor.tick(1149);
    TEST_ASSERT_TRUE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_TRUE(monitor.getOutputs().ledYellow);

    // Exact ON expiry -> buzzer and yellow LED switch OFF together.
    monitor.tick(1150);
    TEST_ASSERT_FALSE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_EQUAL_UINT16(0, monitor.getOutputs().buzzerFreqHz);
    TEST_ASSERT_FALSE(monitor.getOutputs().ledYellow);

    // 1 ms before OFF phase expires -> still off.
    monitor.tick(1499);
    TEST_ASSERT_FALSE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_FALSE(monitor.getOutputs().ledYellow);

    // Exact OFF expiry -> switches back ON at 1000 Hz in sync with yellow LED.
    monitor.tick(1500);
    TEST_ASSERT_TRUE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_EQUAL_UINT16(1000, monitor.getOutputs().buzzerFreqHz);
    TEST_ASSERT_TRUE(monitor.getOutputs().ledYellow);
}

/** @brief Verifies DANGER buzzer and red LED cadence (80 ms ON / 80 ms OFF) across uint32_t rollover. */
void test_danger_buzzer_pattern_and_millis_rollover(void) {
    SafetyMonitor monitor;
    const uint32_t startMs = UINT32_MAX - 50U;
    monitor.begin(startMs);

    monitor.updateDistance(3.0f, startMs);
    TEST_ASSERT_TRUE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_TRUE(monitor.getOutputs().ledRed);

    // 79 ms elapsed (already wrapped past UINT32_MAX) -> still ON.
    monitor.tick(startMs + 79U);
    TEST_ASSERT_TRUE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_TRUE(monitor.getOutputs().ledRed);

    // 80 ms elapsed -> buzzer and red LED toggle OFF cleanly despite wrap-around.
    monitor.tick(startMs + 80U);
    TEST_ASSERT_FALSE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_FALSE(monitor.getOutputs().ledRed);

    // 160 ms elapsed -> toggles back ON at 2400 Hz in sync with red LED.
    monitor.tick(startMs + 160U);
    TEST_ASSERT_TRUE(monitor.getOutputs().buzzerActive);
    TEST_ASSERT_TRUE(monitor.getOutputs().ledRed);
    TEST_ASSERT_EQUAL_UINT16(2400, monitor.getOutputs().buzzerFreqHz);
}

/** @brief Verifies string conversion labels used for OLED UI and UART diagnostics. */
void test_zone_to_string_labels(void) {
    TEST_ASSERT_EQUAL_STRING("SAFE", SafetyMonitor::zoneToString(SafetyZone::SAFE));
    TEST_ASSERT_EQUAL_STRING("WARNING", SafetyMonitor::zoneToString(SafetyZone::WARNING));
    TEST_ASSERT_EQUAL_STRING("DANGER", SafetyMonitor::zoneToString(SafetyZone::DANGER));
    TEST_ASSERT_EQUAL_STRING("OUT_OF_RANGE", SafetyMonitor::zoneToString(SafetyZone::OUT_OF_RANGE));
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();
    RUN_TEST(test_initial_state_is_out_of_range);
    RUN_TEST(test_zone_thresholds_on_approach);
    RUN_TEST(test_hysteresis_prevents_flickering_on_boundaries);
    RUN_TEST(test_out_of_range_handles_negative_and_too_far_values);
    RUN_TEST(test_warning_buzzer_pattern_timing);
    RUN_TEST(test_danger_buzzer_pattern_and_millis_rollover);
    RUN_TEST(test_zone_to_string_labels);
    return UNITY_END();
}