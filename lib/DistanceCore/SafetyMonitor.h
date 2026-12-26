/**
 * @file SafetyMonitor.h
 * @brief Pure C++ distance safety zone classifier and non-blocking alert scheduler.
 *
 * Implements safety-first threshold hysteresis and a rollover-safe acoustic
 * beep pattern generator without any dependency on <Arduino.h> or ESP-IDF,
 * enabling fast host-based unit testing with Unity.
 */

#pragma once

#include <cstdint>

/**
 * @enum SafetyZone
 * @brief Proximity classification zones derived from the measured distance.
 */
enum class SafetyZone : uint8_t {
    OUT_OF_RANGE = 0, ///< No valid echo or measurement outside valid sensor range.
    SAFE,             ///< Object is at a safe distance (> warningThresholdCm).
    WARNING,          ///< Object entered caution range [dangerThresholdCm, warningThresholdCm].
    DANGER            ///< Object is critically close (< dangerThresholdCm).
};

/**
 * @struct SafetyConfig
 * @brief Tunable thresholds, hysteresis band, and acoustic alert timing parameters.
 */
struct SafetyConfig {
    float dangerThresholdCm  = 5.0f;   ///< Distance below which DANGER triggers [cm].
    float warningThresholdCm = 15.0f;  ///< Distance at or below which WARNING triggers [cm].
    float hysteresisCm       = 0.5f;   ///< Extra clearance required to de-escalate a zone [cm].
    float maxValidDistanceCm = 400.0f; ///< Upper bound of trusted ultrasonic measurements [cm].

    uint16_t warningFreqHz = 1000; ///< Buzzer pitch in WARNING zone [Hz].
    uint32_t warningOnMs   = 150;  ///< Buzzer active duration per WARNING cycle [ms].
    uint32_t warningOffMs  = 350;  ///< Buzzer silent pause per WARNING cycle [ms].

    uint16_t dangerFreqHz  = 2400; ///< Buzzer pitch in DANGER zone [Hz].
    uint32_t dangerOnMs    = 80;   ///< Buzzer active duration per DANGER cycle [ms].
    uint32_t dangerOffMs   = 80;   ///< Buzzer silent pause per DANGER cycle [ms].
};

/**
 * @struct MonitorOutputs
 * @brief Hardware-agnostic snapshot of LED, buzzer, and display state.
 */
struct MonitorOutputs {
    SafetyZone zone;       ///< Active safety classification.
    float distanceCm;      ///< Last valid distance in cm, or -1.0f when OUT_OF_RANGE.
    bool ledRed;           ///< True when the red danger LED is ON (pulses in sync with DANGER buzzer).
    bool ledYellow;        ///< True when the yellow warning LED is ON (pulses in sync with WARNING buzzer).
    bool ledGreen;         ///< True when the green safe indicator should be illuminated.
    bool buzzerActive;     ///< True when the passive buzzer should emit sound right now.
    uint16_t buzzerFreqHz; ///< Target PWM frequency [Hz], or 0 when @ref buzzerActive is false.
};

/**
 * @class SafetyMonitor
 * @brief Evaluates proximity safety zones and drives non-blocking alert patterns.
 *
 * Uses asymmetric ("safety-first") hysteresis:
 * - **Escalation** (approaching obstacle) happens immediately at the configured threshold.
 * - **De-escalation** (receding obstacle) requires clearing the threshold plus
 *   @ref SafetyConfig::hysteresisCm to prevent LED/buzzer chatter on zone borders.
 */
class SafetyMonitor {
public:
    /**
     * @brief Constructs a SafetyMonitor with the given configuration.
     * @param config Zone thresholds, hysteresis width, and buzzer timing parameters.
     */
    explicit SafetyMonitor(const SafetyConfig& config = SafetyConfig{});

    /**
     * @brief Resets internal state and anchors the non-blocking alert timer.
     * @param nowMs Current monotonic timestamp in milliseconds (e.g. millis()).
     */
    void begin(uint32_t nowMs);

    /**
     * @brief Feeds a new distance measurement and updates the active safety zone.
     *
     * Entering WARNING or DANGER immediately starts a fresh buzzer ON phase so
     * alerts feel instantaneous. If the zone does not change, advances the
     * ongoing buzzer schedule via @ref tick().
     *
     * @param distanceCm Filtered distance in centimeters (negative or > maxValidDistanceCm
     *                   transitions to @ref SafetyZone::OUT_OF_RANGE).
     * @param nowMs      Current monotonic timestamp in milliseconds.
     */
    void updateDistance(float distanceCm, uint32_t nowMs);

    /**
     * @brief Advances the non-blocking buzzer and alert LED ON/OFF pattern without changing the distance.
     *
     * Should be called frequently from the main loop so acoustic and visual alert cadence remains
     * crisp between ultrasonic sensor pings. Safe across 32-bit millis() rollover.
     *
     * @param nowMs Current monotonic timestamp in milliseconds.
     */
    void tick(uint32_t nowMs);

    /**
     * @brief Returns the currently active safety zone.
     * @return Active @ref SafetyZone value.
     */
    SafetyZone getZone() const;

    /**
     * @brief Builds a complete output snapshot for hardware drivers (LEDs, buzzer, OLED).
     * @return Populated @ref MonitorOutputs structure.
     */
    MonitorOutputs getOutputs() const;

    /**
     * @brief Converts a @ref SafetyZone enum value to a human-readable ASCII label.
     * @param zone Safety zone to format.
     * @return Null-terminated static string ("SAFE", "WARNING", "DANGER", or "OUT_OF_RANGE").
     */
    static const char* zoneToString(SafetyZone zone);

private:
    /**
     * @brief Classifies a distance reading using the current zone and hysteresis rules.
     * @param distanceCm Measured distance in centimeters.
     * @return Evaluated @ref SafetyZone.
     */
    SafetyZone evaluateZone(float distanceCm) const;

    SafetyConfig config_;         ///< Immutable runtime configuration.
    SafetyZone currentZone_;      ///< Currently latched safety zone.
    float lastDistanceCm_;        ///< Last valid distance [cm] or -1.0f if out of range.
    bool buzzerOn_;               ///< Current state of the intermittent alert tone.
    uint32_t buzzerPhaseStartMs_; ///< Timestamp [ms] when the current ON/OFF phase began.
};