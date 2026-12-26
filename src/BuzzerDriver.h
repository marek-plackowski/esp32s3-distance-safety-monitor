/**
 * @file BuzzerDriver.h
 * @brief Hardware LEDC PWM driver for a passive buzzer module (supports active-LOW PNP).
 */

#pragma once

#include <cstdint>

/**
 * @class BuzzerDriver
 * @brief Drives a passive buzzer using ESP32 hardware LEDC PWM without blocking.
 *
 * For active-LOW PNP modules (such as MH-FMD), detaches the PWM peripheral when
 * silent and drives the pin HIGH to cut off coil current completely.
 */
class BuzzerDriver {
public:
    /**
     * @brief Constructs a passive buzzer driver.
     * @param pin       GPIO connected to the buzzer signal (I/O) pin.
     * @param activeLow Set true for PNP modules silenced by HIGH (e.g. MH-FMD).
     * @param channel   ESP32 LEDC channel index (used on Arduino-ESP32 Core 2.x).
     */
    explicit BuzzerDriver(uint8_t pin, bool activeLow = true, uint8_t channel = 0);

    /** @brief Initializes the pin in its silent idle state immediately at boot. */
    void begin();

    /**
     * @brief Updates the buzzer output state cleanly (idempotent if unchanged).
     * @param active True to emit a tone, false to silence the buzzer.
     * @param freqHz Target square-wave frequency in Hz (ignored when @p active is false).
     */
    void apply(bool active, uint16_t freqHz);

    /** @brief Immediately silences the buzzer and drives the pin to its idle level. */
    void stop();

private:
    uint8_t idleLevel() const;

    uint8_t pin_;
    bool activeLow_;
    uint8_t channel_;
    bool isPlaying_;
    uint16_t currentFreqHz_;
};